#include "window.h"
using namespace UiKit;
void Window::registry() {
    auto l = page();
    auto petsBox = card(l);
    auto a = row(petsBox);
    a->addWidget(label("宠物档案", "heading"));
    a->addStretch();
    auto archive = button("归档"), edit = button("编辑档案"), add = button("＋ 新增宠物", "main");
    a->addWidget(archive);
    a->addWidget(edit);
    a->addWidget(add);
    pets = table(petsBox);
    auto planBox = card(l);
    auto b = row(planBox);
    b->addWidget(label("每日喂食计划", "heading"));
    b->addStretch();
    auto remove = button("删除"), toggle = button("启用 / 暂停"), revise = button("调整计划"),
         create = button("＋ 新建计划", "main");
    for (auto btn : {remove, toggle, revise, create})
        b->addWidget(btn);
    plans = table(planBox);
    planBox->addWidget(
        label("管理端运行时按本机时间触发。每条计划每天最多执行一次，离线时记录未发送，不补投。",
              "muted"));
    connect(add, &QPushButton::clicked, this, [this] { editPet(0); });
    connect(edit, &QPushButton::clicked, this, [this] {
        if (int id = selected(pets))
            editPet(id);
    });
    connect(archive, &QPushButton::clicked, this, [this] {
        int id = selected(pets);
        if (id && QMessageBox::question(this, "归档宠物",
                                        "同时删除该宠物的所有计划，保留历史记录。确认归档？") ==
                      QMessageBox::Yes) {
            if (!db.archive(id))
                QMessageBox::warning(this, "归档失败", db.error);
            populate();
            refresh();
        }
    });
    connect(create, &QPushButton::clicked, this, [this] { editPlan(0); });
    connect(revise, &QPushButton::clicked, this, [this] {
        if (int id = selected(plans))
            editPlan(id);
    });
    connect(toggle, &QPushButton::clicked, this, [this] {
        if (int id = selected(plans)) {
            if (!db.run("UPDATE plans SET enabled=1-enabled WHERE id=?", {id}))
                QMessageBox::warning(this, "更新失败", db.error);
            populate();
            refresh();
        }
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        int id = selected(plans);
        if (id && QMessageBox::question(this, "删除计划", "确认删除选中的每日计划？") ==
                      QMessageBox::Yes) {
            if (!db.run("DELETE FROM plans WHERE id=?", {id}))
                QMessageBox::warning(this, "删除失败", db.error);
            populate();
            refresh();
        }
    });
}
void Window::populate() {
    query(pets,
          "SELECT id,name AS 昵称,breed AS 品种,printf('%.1f kg',kg) AS 体重,(SELECT count(*) FROM "
          "plans WHERE pet=pets.id AND enabled) AS 启用计划数 FROM pets WHERE active ORDER BY id");
    query(plans, "SELECT plans.id,name AS 宠物,clock AS 每日时间,grams||' g' AS 投喂量,CASE "
                 "enabled WHEN 1 THEN '已启用' ELSE '已暂停' END AS 状态 FROM plans JOIN pets ON "
                 "pet=pets.id ORDER BY clock");
    for (auto box : {petBox, filter}) {
        QSignalBlocker lock(box);
        auto last = box->currentData();
        box->clear();
        if (box == filter)
            box->addItem("全部宠物", 0);
        for (auto r : db.rows("SELECT id,name,active FROM pets ORDER BY id")) {
            if (box == petBox && !r[2].toBool())
                continue;
            box->addItem(r[1].toString() + (r[2].toBool() ? "" : "（归档）"), r[0]);
        }
        box->setCurrentIndex(qMax(0, box->findData(last)));
    }
}
void Window::editPet(int id) {
    QDialog d(this);
    d.setWindowTitle(id ? "编辑档案" : "新增宠物");
    d.setMinimumWidth(350);
    QFormLayout l(&d);
    l.setSpacing(16);
    QLineEdit name, breed;
    name.setMaxLength(16);
    breed.setMaxLength(24);
    QDoubleSpinBox kg;
    kg.setRange(.1, 150);
    kg.setDecimals(1);
    kg.setValue(4);
    kg.setSuffix(" kg");
    l.addRow("宠物昵称", &name);
    l.addRow("种类 / 品种", &breed);
    l.addRow("当前体重", &kg);
    if (id) {
        auto v = db.rows("SELECT name,breed,kg FROM pets WHERE id=?", {id}).value(0);
        name.setText(v.value(0).toString());
        breed.setText(v.value(1).toString());
        kg.setValue(v.value(2).toDouble());
    }
    auto save = button("保存档案", "main");
    l.addRow(save);
    connect(save, &QPushButton::clicked, &d, [&] {
        if (db.savePet(id, name.text(), breed.text(), kg.value()))
            d.accept();
        else
            QMessageBox::warning(&d, "无法保存", "昵称和品种不能为空，在用昵称不能重复。");
    });
    if (d.exec()) {
        populate();
        refresh();
    }
}
void Window::editPlan(int id) {
    if (!petBox->count()) {
        QMessageBox::information(this, "暂无宠物", "请先添加宠物档案。");
        return;
    }
    QDialog d(this);
    d.setWindowTitle(id ? "调整计划" : "新增每日计划");
    d.setMinimumWidth(350);
    QFormLayout l(&d);
    l.setSpacing(16);
    QComboBox pet;
    for (int i = 0; i < petBox->count(); ++i)
        pet.addItem(petBox->itemText(i), petBox->itemData(i));
    QTimeEdit time(QTime::currentTime().addSecs(60));
    time.setDisplayFormat("HH:mm");
    QSpinBox amount;
    amount.setRange(1, 200);
    amount.setValue(30);
    amount.setSuffix(" g");
    l.addRow("宠物", &pet);
    l.addRow("每天", &time);
    l.addRow("份量", &amount);
    if (id) {
        auto v = db.rows("SELECT pet,clock,grams FROM plans WHERE id=?", {id}).value(0);
        pet.setCurrentIndex(pet.findData(v.value(0)));
        time.setTime(QTime::fromString(v.value(1).toString(), "HH:mm"));
        amount.setValue(v.value(2).toInt());
    }
    auto save = button(id ? "保存调整" : "保存并启用", "main");
    l.addRow(save);
    connect(save, &QPushButton::clicked, &d, [&] {
        if (db.savePlan(id, pet.currentData().toInt(), time.time(), amount.value()))
            d.accept();
        else
            QMessageBox::warning(&d, "无法保存", "同一宠物同一分钟只能设置一条计划。");
    });
    if (d.exec()) {
        populate();
        refresh();
    }
}

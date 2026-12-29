#include "window.h"
using namespace UiKit;
void Window::records() {
    auto l = page();
    auto top = card(l);
    auto title = row(top);
    title->addWidget(label("近 7 天成功投喂量  /  g", "heading"));
    title->addStretch();
    filter = new QComboBox;
    filter->setMinimumWidth(170);
    title->addWidget(filter);
    week = new QChartView;
    week->setMinimumHeight(155);
    week->setRenderHint(QPainter::Antialiasing);
    top->addWidget(week, 1);
    auto panel = card(l);
    panel->addWidget(label("投喂明细", "heading"));
    history = table(panel);
    l->setStretch(0, 4);
    l->setStretch(1, 5);
    connect(filter, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
}
void Window::refresh() {
    auto day = QDate::currentDate().toString(Qt::ISODate);
    auto today = db.rows("SELECT IFNULL(SUM(grams),0),COUNT(*) FROM feeds WHERE result='成功' AND "
                         "stamp>=? AND stamp<?",
                         {day, QDate::currentDate().addDays(1).toString(Qt::ISODate)})
                     .value(0);
    metric[3]->setText(QString::number(today.value(0).toInt()) + " g");
    summary->setText(QString("共 %1 次  ·  全部宠物").arg(today.value(1).toInt()));
    auto n = db.scalar("SELECT count(*) FROM plans WHERE enabled").toInt();
    nextMeal->setText(n ? QString("已启用 %1 条每日计划").arg(n) : "暂无启用的每日计划");
    query(
        recent,
        "SELECT seq,substr(stamp,12) AS 时间,nickname AS 宠物,source AS 方式,grams||' g' AS "
        "份量,result AS 状态,detail AS 设备反馈 FROM feeds ORDER BY stamp DESC,rowid DESC LIMIT 5");
    query(history,
          "SELECT seq,substr(stamp,6) AS 时间,nickname AS 宠物,source AS 方式,grams||' g' AS "
          "份量,result AS 状态,detail AS 反馈 FROM feeds WHERE ?=0 OR pet=? ORDER BY stamp "
          "DESC,rowid DESC",
          {filter->currentData(), filter->currentData()});
    for (auto view : {history, recent}) {
        auto h = view->horizontalHeader();
        h->setSectionResizeMode(6, QHeaderView::Fixed);
        h->resizeSection(6, 218);
        if (view == history) {
            h->setSectionResizeMode(1, QHeaderView::Fixed);
            h->resizeSection(1, 158);
        }
    }
    drawWeek();
}
void Window::diagnostics() {
    auto panel = card(page());
    auto header = row(panel);
    header->addWidget(label("通信日志", "heading"));
    header->addStretch();
    auto link = button("断开连接"), clear = button("清空"), save = button("保存日志", "main");
    link->setCheckable(true);
    header->addWidget(link);
    header->addWidget(clear);
    header->addWidget(save);
    panel->addWidget(label("PT-01    /    TCP 127.0.0.1:46406    /    TX 下发命令    RX "
                           "接收状态与应答    /    最近 500 行",
                           "muted"));
    log = new QPlainTextEdit;
    log->setReadOnly(true);
    log->setMaximumBlockCount(500);
    panel->addWidget(log, 1);
    connect(link, &QPushButton::toggled, this, [this, link](bool pause) {
        control.setEnabled(!pause);
        link->setText(pause ? "重新连接" : "断开连接");
    });
    connect(clear, &QPushButton::clicked, log, &QPlainTextEdit::clear);
    connect(save, &QPushButton::clicked, this, [this] {
        auto file =
            QFileDialog::getSaveFileName(this, "保存通信日志", "PT-01.txt", "文本文件 (*.txt)");
        if (file.isEmpty())
            return;
        QSaveFile out(file);
        auto data = log->toPlainText().toUtf8();
        if (!out.open(QIODevice::WriteOnly) || out.write(data) != data.size() || !out.commit())
            QMessageBox::warning(this, "日志未保存", out.errorString());
    });
}

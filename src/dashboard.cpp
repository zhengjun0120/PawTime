#include "window.h"
using namespace UiKit;
void Window::dashboard() {
    auto l = page();
    auto metrics = row(l);
    QStringList titles = {"粮仓余量", "环境温度", "相对湿度", "今日成功投喂"};
    QStringList notes = {"", "正常 15 – 30 °C", "正常 30 – 75 %", ""};
    for (int i = 0; i < 4; i++) {
        auto b = card(metrics);
        b->setSpacing(5);
        auto top = row(b);
        top->addWidget(label(titles[i], "muted"));
        top->addStretch();
        auto dot = label("●");
        dot->setStyleSheet("color:" +
                           QStringList{"#18a87d", "#f39642", "#5596dc", "#ae84d9"}.at(i));
        top->addWidget(dot);
        metric[i] = label("—", "big");
        b->addWidget(metric[i]);
        if (i == 0) {
            level = new QProgressBar;
            level->setRange(0, 2000);
            level->setTextVisible(false);
            b->addWidget(level);
        } else if (i == 3) {
            summary = label("", "muted");
            b->addWidget(summary);
        } else
            b->addWidget(label(notes[i], "muted"));
        metrics->setStretch(i, 1);
    }
    auto middle = row(l);
    l->setStretch(1, 5);
    auto chart = card(middle);
    auto h = row(chart);
    h->addWidget(label("环境趋势", "heading"));
    h->addStretch();
    h->addWidget(label("最近 30 次采样", "muted"));
    trend = new QChartView;
    trend->setRenderHint(QPainter::Antialiasing);
    trend->setMinimumSize(300, 135);
    chart->addWidget(trend, 1);
    alert = label("", "ok");
    chart->addWidget(alert);
    auto manual = card(middle);
    middle->setStretch(0, 3);
    middle->setStretch(1, 2);
    auto caption = row(manual);
    caption->addWidget(label("即时投喂", "heading"));
    caption->addStretch();
    auto cat = label("");
    cat->setPixmap(mascot().scaledToHeight(58, Qt::SmoothTransformation));
    caption->addWidget(cat);
    auto fields = row(manual);
    petBox = new QComboBox;
    petBox->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    grams = new QSpinBox;
    grams->setRange(1, 200);
    grams->setSuffix(" g");
    grams->setValue(30);
    for (auto pair : QList<QPair<QString, QWidget *>>{{"选择宠物", petBox}, {"投喂份量", grams}}) {
        auto field = new QVBoxLayout;
        fields->addLayout(field, 1);
        field->addWidget(label(pair.first, "muted"));
        field->addWidget(pair.second);
    }
    manual->addStretch();
    feedNow = button("立即投喂", "main");
    manual->addWidget(feedNow);
    feedback = label("单次可投喂 1 – 200 g", "muted");
    manual->addWidget(feedback);
    connect(feedNow, &QPushButton::clicked, this, [this] {
        if (petBox->currentIndex() < 0) {
            feedback->setText("请先添加宠物");
            return;
        }
        feedNow->setEnabled(false);
        feedback->setText("等待设备应答…");
        if (control.feed(petBox->currentData().toInt(), grams->value()).isEmpty()) {
            feedback->setText("投喂未发送，请检查档案和数据库");
            feedNow->setEnabled(control.online);
        }
    });
    auto bottom = card(l);
    l->setStretch(2, 4);
    auto row1 = row(bottom);
    row1->addWidget(label("最近投喂", "heading"));
    row1->addStretch();
    nextMeal = label("", "muted");
    row1->addWidget(nextMeal);
    recent = table(bottom);
}
void Window::showState() {
    bool on = control.online;
    badge->setText(on ? "●   PT-01 在线" : "○   PT-01 离线");
    auto display = [](QLabel *l, bool ok) {
        l->setObjectName(ok ? "ok" : "warn");
        l->style()->unpolish(l);
        l->style()->polish(l);
    };
    display(badge, on);
    display(alert, control.warning().isEmpty());
    alert->setText(control.warning().isEmpty() ? "设备运行正常    ·    每 2 秒上报"
                                               : control.warning());
    metric[0]->setText(on ? QString::number(control.stock) + " g" : "—");
    metric[1]->setText(on ? QString::number(control.temp, 'f', 1) + " °C" : "—");
    metric[2]->setText(on ? QString::number(control.rh) + " %" : "—");
    level->setValue(on ? control.stock : 0);
    feedNow->setEnabled(on &&
                        !db.scalar("SELECT COUNT(*) FROM feeds WHERE result='等待中'").toInt());
    drawTrend();
}

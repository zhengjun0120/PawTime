#include "feeder.h"
#include "style.h"
using namespace UiKit;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    apply();
    Feeder device;
    QWidget window;
    window.setWindowTitle("PawTime  |  喂食器模拟器");
    window.setObjectName("root");
    window.resize(760, 600);
    auto layout = new QVBoxLayout(&window);
    layout->setContentsMargins(24, 22, 24, 22);
    layout->setSpacing(16);
    auto head = row(layout);
    head->addWidget(label("喂食器模拟器", "title"));
    head->addStretch();
    auto status = label("PT-01   /   TCP 46406", "ok");
    head->addWidget(status);
    auto stop = button("停止监听");
    head->addWidget(stop);
    auto box = card(layout);
    auto fields = row(box);
    auto input = [&](QString text, int min, int max, int val, QString unit) {
        auto l = new QVBoxLayout;
        fields->addLayout(l);
        l->addWidget(label(text, "muted"));
        auto spin = new QSpinBox;
        spin->setRange(min, max);
        spin->setValue(val);
        spin->setSuffix(unit);
        l->addWidget(spin);
        return spin;
    };
    auto stock = input("粮仓余量", 0, 2000, device.stock, " g");
    auto temp = input("温度基准", 0, 50, device.base, " °C");
    auto rh = input("湿度基准", 0, 100, device.humidity, " %");
    auto send = button("更新并上报", "main");
    fields->addWidget(send, 0, Qt::AlignBottom);
    auto ops = row(box);
    auto low = button("模拟缺粮");
    auto normal = button("恢复正常");
    auto drop = new QCheckBox("丢弃下次应答");
    auto pause = new QCheckBox("暂停上报");
    ops->addWidget(low);
    ops->addWidget(normal);
    ops->addStretch();
    ops->addWidget(drop);
    ops->addWidget(pause);
    box->addWidget(
        label("每 2 秒上报一次。温度波动 ±0.6 °C，湿度波动 ±2%。暂停时也不发送应答。", "muted"));
    auto logHead = row(layout);
    logHead->addWidget(label("设备收发日志", "heading"));
    logHead->addStretch();
    logHead->addWidget(label("127.0.0.1    /    JSON Lines", "muted"));
    auto log = new QPlainTextEdit;
    log->setReadOnly(true);
    log->setMaximumBlockCount(300);
    layout->addWidget(log, 1);
    QObject::connect(&device, &Feeder::event, [=](QString text) {
        log->appendPlainText(QTime::currentTime().toString("HH:mm:ss  ") + text);
    });
    QObject::connect(&device, &Feeder::changed, [&] {
        stock->setValue(device.stock);
        drop->setChecked(device.drop);
    });
    QObject::connect(drop, &QCheckBox::toggled, [&](bool v) { device.drop = v; });
    QObject::connect(pause, &QCheckBox::toggled, [&](bool v) {
        device.silent = v;
        device.report();
    });
    QObject::connect(send, &QPushButton::clicked, [&] {
        device.stock = stock->value();
        device.base = temp->value();
        device.humidity = rh->value();
        device.report();
    });
    QObject::connect(low, &QPushButton::clicked, [=] {
        stock->setValue(5);
        send->click();
    });
    QObject::connect(normal, &QPushButton::clicked, [=] {
        stock->setValue(1360);
        temp->setValue(24);
        rh->setValue(55);
        drop->setChecked(false);
        pause->setChecked(false);
        send->click();
    });
    bool started = false;
    auto toggle = [&] {
        if (started) {
            device.stop();
            started = false;
        } else if (!(started = device.start())) {
            log->appendPlainText("监听失败，请检查端口是否已被其它模拟器占用。" + device.error());
        }
        stop->setText(started ? "停止监听" : "开始监听");
        status->setText(started ? "PT-01   /   TCP 46406" : "未监听");
    };
    QObject::connect(stop, &QPushButton::clicked, toggle);
    toggle();
    window.show();
    int result = app.exec();
    device.stop();
    return result;
}

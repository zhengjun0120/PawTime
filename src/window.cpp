#include "window.h"
#include <QSqlError>
#include <QSqlQuery>
using namespace UiKit;
Window::Window(Store &s, Controller &controller) : db(s), control(controller) {
    setObjectName("root");
    setWindowTitle("PawTime  |  智能宠物喂养与环境监测系统");
    resize(1170, 760);
    auto root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto side = new QFrame;
    side->setObjectName("side");
    side->setFixedWidth(204);
    root->addWidget(side);
    auto nav = new QVBoxLayout(side);
    nav->setContentsMargins(18, 26, 18, 26);
    nav->setSpacing(9);
    auto brand = row(nav);
    auto icon = label("");
    icon->setPixmap(mascot().scaledToHeight(46, Qt::SmoothTransformation));
    brand->setSpacing(2);
    brand->addWidget(icon);
    brand->addWidget(label("PawTime", "brand"));
    brand->addStretch();
    nav->addSpacing(24);
    nav->addWidget(label("    日常管理", "sideText"));
    nav->addSpacing(2);
    auto content = new QVBoxLayout;
    root->addLayout(content, 1);
    content->setContentsMargins(26, 20, 26, 22);
    content->setSpacing(14);
    auto header = row(content);
    auto title = label("喂养概览", "title");
    header->addWidget(title);
    header->addStretch();
    clockLabel = label("", "muted");
    header->addWidget(clockLabel);
    badge = label("", "ok");
    header->addWidget(badge);
    content->addWidget(pages, 1);
    auto group = new QButtonGroup(this);
    QStringList names = {"喂养概览", "宠物与计划", "记录与统计", "设备与通信"};
    QStringList marks = {"◈", "◷", "▥", "⇄"};
    for (int i = 0; i < names.size(); i++) {
        auto b = button(marks[i] + "    " + names[i], "nav");
        b->setCheckable(true);
        group->addButton(b, i);
        nav->addWidget(b);
        b->setChecked(i == 0);
        connect(b, &QPushButton::clicked, this, [=, this] {
            title->setText(names[i]);
            pages->setCurrentIndex(i);
            if (i == 2)
                drawWeek();
        });
    }
    nav->addStretch();
    nav->addWidget(label("    模拟喂食器   PT-01", "sideText"));
    nav->addWidget(label("    127.0.0.1 : 46406", "sideText"));
    nav->addSpacing(8);
    auto launch = button("打开模拟器");
    nav->addWidget(launch);
    connect(launch, &QPushButton::clicked, this, [this] {
        if (control.online) {
            QMessageBox::information(this, "设备在线", "模拟器已连接，请切换到模拟器窗口。");
            return;
        }
        if (!QProcess::startDetached(QCoreApplication::applicationDirPath() + "/FeederSim.exe",
                                     QStringList{}))
            QMessageBox::warning(this, "启动失败", "请确认同目录存在 FeederSim.exe");
    });
    dashboard();
    registry();
    records();
    diagnostics();
    connect(&control, &Controller::state, this, &Window::showState);
    connect(&control, &Controller::updated, this, &Window::refresh);
    connect(&control, &Controller::outcome, this, [this](QString s) {
        feedback->setText(s);
        feedNow->setEnabled(control.online);
    });
    connect(&control, &Controller::event, this, [this](QString text) {
        auto line = QTime::currentTime().toString("HH:mm:ss  ") + text;
        log->appendPlainText(line);
        if (qEnvironmentVariableIsSet("PAWTIME_TRACE"))
            qInfo().noquote() << line;
    });
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this, day = QDate::currentDate()]() mutable {
        if (day != QDate::currentDate()) {
            day = QDate::currentDate();
            refresh();
        }
    });
    connect(timer, &QTimer::timeout, this, [this] {
        clockLabel->setText(QDateTime::currentDateTime().toString("yyyy / MM / dd      HH:mm:ss"));
    });
    timer->start(1000);
    populate();
    refresh();
    showState();
}
QVBoxLayout *Window::page() {
    auto widget = new QWidget;
    auto l = new QVBoxLayout(widget);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);
    pages->addWidget(widget);
    return l;
}
QTableView *Window::table(QBoxLayout *l) {
    auto v = new QTableView;
    v->setModel(new QSqlQueryModel(v));
    v->setShowGrid(false);
    v->setSelectionBehavior(QAbstractItemView::SelectRows);
    v->setSelectionMode(QAbstractItemView::SingleSelection);
    v->verticalHeader()->hide();
    v->verticalHeader()->setDefaultSectionSize(38);
    v->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    v->horizontalHeader()->setHighlightSections(false);
    v->setMinimumHeight(100);
    l->addWidget(v, 1);
    return v;
}
void Window::query(QTableView *v, QString sql, QVariantList args) {
    QSqlQuery q(db.connection());
    q.prepare(sql);
    for (auto a : args)
        q.addBindValue(a);
    if (!q.exec()) {
        qWarning() << q.lastError();
        return;
    }
    static_cast<QSqlQueryModel *>(v->model())->setQuery(std::move(q));
    v->hideColumn(0);
}
int Window::selected(QTableView *v) {
    int id = v->model()->index(v->currentIndex().row(), 0).data().toInt();
    if (!id)
        QMessageBox::information(this, "选择记录", "请先选中一行。");
    return id;
}

#include "window.h"
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("PawTime");
    UiKit::apply();
    auto dir = qEnvironmentVariable(
        "PAWTIME_HOME", QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    QDir().mkpath(dir);
    QLockFile lock(dir + "/client.lock");
    if (!lock.tryLock()) {
        QMessageBox::warning(nullptr, "PawTime", "管理端已运行，或数据目录无法写入。");
        return 1;
    }
    Store db;
    if (!db.open(dir + "/paw.sqlite")) {
        QMessageBox::critical(nullptr, "数据库无法打开", db.error);
        return 2;
    }
    Controller controller(db);
    Window w(db, controller);
    w.show();
    return app.exec();
}

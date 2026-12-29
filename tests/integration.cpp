#include "controller.h"
#include "feeder.h"
#include <QtTest>
class Integration : public QObject {
    Q_OBJECT
private slots:
    void persistence() {
        QTemporaryDir dir;
        auto path = dir.filePath("test.db");
        {
            Store s;
            QVERIFY(s.open(path));
            const auto pets = s.rows("SELECT name,breed FROM pets ORDER BY id");
            QCOMPARE(pets.size(), 2);
            QCOMPARE(pets[0], QVariantList({"耄耋", "橘猫"}));
            QCOMPARE(pets[1], QVariantList({"丑橘", "橘猫"}));
            QVERIFY(s.savePet(0, "O'Neil", "猫", 3));
            QVERIFY(!s.savePet(0, "O'Neil", "猫", 3));
            QVERIFY(s.savePlan(0, 3, QTime(7, 3), 70));
            QVERIFY(!s.savePlan(0, 3, QTime(7, 3), 30));
        }
        Store s;
        QVERIFY(s.open(path));
        QCOMPARE(s.scalar("SELECT name FROM pets WHERE id=3").toString(), "O'Neil");
        QVERIFY(s.archive(3));
        QCOMPARE(s.scalar("SELECT count(*) FROM plans WHERE pet=3").toInt(), 0);
    }
    void schedule() {
        Store s;
        QVERIFY(s.open(":memory:"));
        Controller c(s);
        QVERIFY(s.run("UPDATE plans SET enabled=1 WHERE id=1"));
        auto at = QDateTime(QDate(2030, 4, 1), QTime(8, 0));
        c.due(at);
        c.due(at.addSecs(5));
        QCOMPARE(s.scalar("SELECT count(*) FROM feeds").toInt(), 1);
        QCOMPARE(s.scalar("SELECT result FROM feeds").toString(), "未发送");
        c.due(at.addDays(1));
        QCOMPARE(s.scalar("SELECT count(*) FROM feeds").toInt(), 2);
    }
    void tcp() {
        Store s;
        QVERIFY(s.open(":memory:"));
        Feeder f;
        QVERIFY(f.start(0));
        auto port = f.port();
        Controller c(s, port);
        QTRY_VERIFY(c.online);
        QCOMPARE(c.stock, 1360);
        c.feed(1, 30);
        QTRY_COMPARE(s.scalar("SELECT result FROM feeds").toString(), "成功");
        QCOMPARE(c.stock, 1330);
        f.stock = 5;
        f.base = 35;
        f.report();
        QTRY_VERIFY(c.warning().contains("温度异常"));
        auto seq = c.feed(2, 55);
        QTRY_COMPARE(s.scalar("SELECT result FROM feeds WHERE seq=?", {seq}).toString(), "拒绝");
        f.stop();
        QTRY_VERIFY(!c.online);
        QVERIFY(f.start(port));
        QTRY_VERIFY(c.online);
    }
    void startupSchedule() {
        Store s;
        QVERIFY(s.open(":memory:"));
        Feeder f;
        QVERIFY(f.start(0));
        QVERIFY(s.run("UPDATE plans SET enabled=1,clock=? WHERE id=1",
                      {QTime::currentTime().toString("HH:mm")}));
        Controller c(s, f.port());
        QTRY_VERIFY(c.online);
        QTRY_COMPARE_WITH_TIMEOUT(s.scalar("SELECT result FROM feeds").toString(), QString("成功"),
                                  2200);
        QCOMPARE(f.stock, 1325);
    }
    void burstStatus() {
        Store s;
        QVERIFY(s.open(":memory:"));
        Feeder f;
        QVERIFY(f.start(0));
        Controller c(s, f.port());
        QTRY_VERIFY(c.online);
        f.stock = 890;
        f.report();
        f.stock = 210;
        f.report();
        f.stock = 37;
        f.report();
        QTRY_COMPARE(c.stock, 37);
        QCOMPARE(s.scalar("SELECT stock FROM samples ORDER BY stamp DESC LIMIT 1").toInt(), 37);
    }
    void heartbeat() {
        Store s;
        QVERIFY(s.open(":memory:"));
        Feeder f;
        QVERIFY(f.start(0));
        Controller c(s, f.port());
        QTRY_VERIFY(c.online);
        f.silent = true;
        QTRY_VERIFY_WITH_TIMEOUT(!c.online, 8200);
        f.silent = false;
        QTRY_VERIFY(c.online);
    }
    void missingAck() {
        Store s;
        QVERIFY(s.open(":memory:"));
        Feeder f;
        QVERIFY(f.start(0));
        Controller c(s, f.port());
        QTRY_VERIFY(c.online);
        f.drop = true;
        c.feed(1, 25);
        QTRY_COMPARE(s.scalar("SELECT result FROM feeds").toString(), "待核实");
        QCOMPARE(f.stock, 1335);
    }
};
QTEST_GUILESS_MAIN(Integration)
#include "integration.moc"

#include "feeder.h"
#include <QtTest>
class Protocol : public QObject {
    Q_OBJECT
    QJsonObject cmd() {
        auto p = Wire::packet("feed");
        p["pet"] = 1;
        p["grams"] = 30;
        return p;
    }
private slots:
    void splitAndMerge() {
        Wire::Decoder d;
        bool err;
        auto bytes = Wire::line(cmd());
        QVERIFY(d.take(bytes.left(6), err).isEmpty());
        auto frames = d.take(bytes.mid(6) + bytes, err);
        QCOMPARE(frames.size(), 2);
        QVERIFY(!err);
        QVERIFY(Wire::valid(frames[0]));
    }
    void rejectBadInput() {
        Feeder f;
        auto p = cmd();
        for (double x : {0., -1., 3.5, 201.}) {
            p["grams"] = x;
            QVERIFY(f.execute(p).isEmpty());
        }
        p = cmd();
        p["device"] = "other";
        QVERIFY(f.execute(p).isEmpty());
        QCOMPARE(f.stock, 1360);
    }
    void duplicate() {
        Feeder f;
        auto c = cmd();
        auto a = f.execute(c);
        QVERIFY(a["ok"].toBool());
        QCOMPARE(f.execute(c), a);
        QCOMPARE(f.stock, 1330);
    }
    void emptyBin() {
        Feeder f;
        f.stock = 10;
        QVERIFY(!f.execute(cmd())["ok"].toBool());
        QCOMPARE(f.stock, 10);
    }
    void limit() {
        Wire::Decoder d;
        bool err;
        d.take(QByteArray(4097, 'x'), err);
        QVERIFY(err);
    }
};
QTEST_GUILESS_MAIN(Protocol)
#include "protocol.moc"

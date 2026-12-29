#pragma once
#include "store.h"
#include "wire.h"
#include <QElapsedTimer>
#include <QTcpSocket>
#include <QTimer>
class Controller : public QObject {
    Q_OBJECT
    Store &store;
    QTcpSocket socket;
    Wire::Decoder decoder;
    QTimer poll;
    QElapsedTimer heart, startup;
    QDateTime firstScan = QDateTime::currentDateTime();
    QHash<QString, qint64> pending;
    QString lastSample;
    quint16 port;
    bool enabled = true;
    void receive();
    void finish(QString seq, QString result, QString detail);
    void tick();

public:
    explicit Controller(Store &, quint16 port = Wire::port);
    ~Controller() override { socket.abort(); }
    bool online = false;
    int stock = 0, rh = 0;
    double temp = 0;
    QString warning() const;
    QString feed(int pet, int grams, int plan = 0, QDateTime when = QDateTime::currentDateTime());
    void due(QDateTime when);
    void setEnabled(bool);
signals:
    void event(QString text);
    void state();
    void updated();
    void outcome(QString text);
};

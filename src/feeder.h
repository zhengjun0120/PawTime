#pragma once
#include "wire.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
class Feeder : public QObject {
    Q_OBJECT
    QTcpServer server;
    QTcpSocket *peer = nullptr;
    Wire::Decoder decoder;
    QHash<QString, QJsonObject> replies;
    QTimer timer;
    int tick = 0;
    void read();
    void send(QJsonObject p);

public:
    int stock = 1360, base = 24, humidity = 55;
    bool silent = false, drop = false;
    explicit Feeder(QObject *parent = nullptr);
    ~Feeder() override {
        if (peer)
            peer->abort();
    }
    bool start(quint16 port = Wire::port);
    void stop();
    quint16 port() const { return server.serverPort(); }
    QString error() const { return server.errorString(); }
    void report();
    QJsonObject execute(QJsonObject command);
signals:
    void event(QString text);
    void changed();
};

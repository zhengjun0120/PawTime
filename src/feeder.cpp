#include "feeder.h"
#include <cmath>
Feeder::Feeder(QObject *parent) : QObject(parent) {
    connect(&server, &QTcpServer::newConnection, this, [this] {
        auto s = server.nextPendingConnection();
        if (peer) {
            s->disconnectFromHost();
            s->deleteLater();
            return;
        }
        peer = s;
        decoder.reset();
        s->setReadBufferSize(8192);
        connect(s, &QTcpSocket::readyRead, this, &Feeder::read);
        connect(s, &QTcpSocket::disconnected, this, [this, s] {
            if (peer == s)
                peer = nullptr;
            s->deleteLater();
            emit event("客户端断开");
        });
        emit event("管理端已连接");
        report();
    });
    connect(&timer, &QTimer::timeout, this, [this] {
        ++tick;
        report();
    });
}
bool Feeder::start(quint16 port) {
    if (!server.listen(QHostAddress::LocalHost, port))
        return false;
    timer.start(2000);
    emit event("监听 127.0.0.1:" + QString::number(server.serverPort()));
    return true;
}
void Feeder::stop() {
    server.close();
    timer.stop();
    if (peer)
        peer->abort();
    emit event("已停止监听");
}
void Feeder::send(QJsonObject p) {
    if (!peer || silent)
        return;
    auto bytes = Wire::line(p);
    peer->write(bytes);
    emit event("TX " + QString::fromUtf8(bytes).trimmed());
}
void Feeder::report() {
    auto p = Wire::packet("status");
    p["stock"] = stock;
    p["temp10"] = base * 10 + qRound(6 * std::sin(tick * .23));
    p["rh"] = qBound(0, humidity + qRound(2 * std::sin(tick * .37)), 100);
    send(p);
}
// 单个模拟器会话内缓存命令结果，重发同一序号时不重复扣粮。
QJsonObject Feeder::execute(QJsonObject cmd) {
    if (!Wire::valid(cmd) || cmd["type"] != "feed")
        return {};
    auto seq = cmd["seq"].toString();
    if (replies.contains(seq))
        return replies.value(seq);
    int grams = cmd["grams"].toInt();
    bool ok = stock >= grams;
    if (ok)
        stock -= grams;
    auto ack = Wire::packet("ack");
    ack["seq"] = seq;
    ack["ok"] = ok;
    ack["grams"] = grams;
    ack["stock"] = stock;
    ack["reason"] = ok ? "投喂完成" : "粮食不足";
    replies.insert(seq, ack);
    emit changed();
    return ack;
}
void Feeder::read() {
    bool overflow;
    auto frames = decoder.take(peer->readAll(), overflow);
    if (overflow) {
        peer->abort();
        return;
    }
    for (auto cmd : frames) {
        emit event("RX " + QString::fromUtf8(Wire::line(cmd)).trimmed());
        auto ack = execute(cmd);
        if (ack.isEmpty()) {
            emit event("无效命令，已忽略");
            continue;
        }
        if (drop) {
            drop = false;
            emit changed();
            emit event("已模拟丢失一次应答");
        } else
            send(ack);
        report();
    }
}

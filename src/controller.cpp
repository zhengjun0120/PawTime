#include "controller.h"
#include <QSet>
Controller::Controller(Store &s, quint16 p) : store(s), port(p) {
    connect(&poll, &QTimer::timeout, this, &Controller::tick);
    connect(&socket, &QTcpSocket::connected, this, [this] {
        heart.start();
        emit event("TCP 已连接，等待 PT-01 状态");
    });
    connect(&socket, &QTcpSocket::disconnected, this, [this] {
        online = false;
        decoder.reset();
        emit state();
        emit event("TCP 连接已断开");
        for (auto id : pending.keys())
            finish(id, "待核实", "应答前断线");
    });
    socket.setReadBufferSize(8192);
    connect(&socket, &QTcpSocket::readyRead, this, &Controller::receive);
    startup.start();
    poll.start(500);
}
void Controller::setEnabled(bool on) {
    enabled = on;
    if (!on)
        socket.abort();
    else
        tick();
}
void Controller::tick() {
    if (enabled && socket.state() == QAbstractSocket::UnconnectedState)
        socket.connectToHost(QHostAddress::LocalHost, port);
    if (socket.state() == QAbstractSocket::ConnectedState && heart.elapsed() > 6500) {
        emit event("心跳超时");
        socket.abort();
    }
    for (auto id : pending.keys())
        if (QDateTime::currentMSecsSinceEpoch() - pending.value(id) > 3000)
            finish(id, "待核实", "应答超时，勿重复投喂");
    // 首次扫描等首帧，最多两秒。保留进程启动时所在的分钟，避免跨分漏检。
    if (firstScan.isValid()) {
        if (!online && startup.elapsed() < 2000)
            return;
        auto when = firstScan;
        firstScan = QDateTime();
        due(when);
    }
    due(QDateTime::currentDateTime());
}
QString Controller::warning() const {
    if (!online)
        return "设备离线，请检查模拟器";
    QStringList a;
    if (stock < 150)
        a << "余粮不足 150 g";
    if (temp > 30 || temp < 15)
        a << "温度异常";
    if (rh > 75 || rh < 30)
        a << "湿度异常";
    return a.join("   /   ");
}
void Controller::receive() {
    bool overflow;
    auto packets = decoder.take(socket.readAll(), overflow);
    if (overflow) {
        emit event("报文过长，断开");
        socket.abort();
        return;
    }
    for (auto p : packets) {
        if (!Wire::valid(p)) {
            emit event("格式错误，忽略该报文");
            continue;
        }
        emit event("RX " + QString::fromUtf8(Wire::line(p)).trimmed());
        const auto seq = p["seq"].toString();
        if (p["type"] == "status") {
            auto before = warning();
            online = true;
            heart.restart();
            stock = p["stock"].toInt();
            temp = p["temp10"].toInt() / 10.;
            rh = p["rh"].toInt();
            auto stamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
            if (lastSample != stamp) {
                if (!store.run("INSERT OR REPLACE INTO samples VALUES(?,?,?,?)",
                               {stamp, temp, rh, stock}))
                    emit event(store.error);
                lastSample = stamp;
            }
            if (before != warning())
                emit event(warning().isEmpty() ? "设备状态正常" : "告警 " + warning());
            emit state();
        } else if (p["type"] == "ack") {
            if (!pending.contains(seq) ||
                store.scalar("SELECT grams FROM feeds WHERE seq=?", {seq}).toInt() !=
                    p["grams"].toInt()) {
                emit event("未匹配的应答，已忽略");
                continue;
            }
            stock = p["stock"].toInt();
            finish(seq, p["ok"].toBool() ? "成功" : "拒绝", p["reason"].toString());
            emit state();
        }
    }
}
void Controller::finish(QString seq, QString result, QString detail) {
    pending.remove(seq);
    if (!store.run("UPDATE feeds SET result=?,detail=? WHERE seq=?", {result, detail, seq})) {
        emit event(store.error);
        emit outcome("写入异常，请核实");
        return;
    }
    emit event(result + " · " + detail);
    emit outcome(result + " · " + detail);
    emit updated();
}
QString Controller::feed(int pet, int grams, int plan, QDateTime when) {
    QString name = store.scalar("SELECT name FROM pets WHERE active AND id=?", {pet}).toString();
    if (name.isEmpty() || grams < 1 || grams > 200)
        return {};
    auto cmd = Wire::packet("feed");
    cmd["pet"] = pet;
    cmd["grams"] = grams;
    auto seq = cmd["seq"].toString();
    QString stamp = when.toString("yyyy-MM-dd HH:mm:ss");
    // 先占用计划当天的唯一执行位置，再下发指令。换日才能再次执行。
    QVariant slot = plan ? QVariant(QString::number(plan) + "@" + stamp.left(10)) : QVariant();
    if (!store.run(
            "INSERT INTO feeds VALUES(?,?,?,?,?,?,?,?,?)",
            {seq, pet, name, stamp, grams, plan ? "定时" : "手动", "等待中", "等待应答", slot})) {
        emit event(store.error);
        return {};
    }
    if (!online) {
        finish(seq, "未发送", "设备离线");
        return seq;
    }
    pending.insert(seq, QDateTime::currentMSecsSinceEpoch());
    auto bytes = Wire::line(cmd);
    if (socket.write(bytes) != bytes.size()) {
        finish(seq, "待核实", "写入异常");
        return seq;
    }
    emit event("TX " + QString::fromUtf8(bytes).trimmed());
    emit updated();
    return seq;
}
void Controller::due(QDateTime when) {
    for (auto r : store.rows("SELECT id,pet,grams FROM plans WHERE enabled AND clock=? AND NOT "
                             "EXISTS(SELECT 1 FROM feeds WHERE slot=plans.id||'@'||?)",
                             {when.toString("HH:mm"), when.toString("yyyy-MM-dd")}))
        feed(r[1].toInt(), r[2].toInt(), r[0].toInt(), when);
}

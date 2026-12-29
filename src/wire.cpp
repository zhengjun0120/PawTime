#include "wire.h"
#include <QDateTime>
#include <QJsonDocument>
#include <QUuid>

namespace Wire {
QJsonObject packet(QString type) {
    return {{"device", "PT-01"},
            {"type", type},
            {"seq", QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {"time", QDateTime::currentDateTime().toString(Qt::ISODateWithMs)}};
}
QByteArray line(const QJsonObject &p) {
    return QJsonDocument(p).toJson(QJsonDocument::Compact) + '\n';
}
bool number(QJsonObject p, QString key, int low, int high) {
    auto value = p.value(key);
    return value.isDouble() && value.toDouble() >= low && value.toDouble() <= high &&
           value.toDouble() == value.toInt();
}
bool valid(const QJsonObject &p) {
    if (p["device"] != "PT-01" || QUuid(p["seq"].toString()).isNull() ||
        !QDateTime::fromString(p["time"].toString(), Qt::ISODateWithMs).isValid())
        return false;
    auto t = p["type"].toString();
    if (t == "status")
        return number(p, "stock", 0, 2000) && number(p, "temp10", -400, 800) &&
               number(p, "rh", 0, 100);
    if (t == "feed")
        return number(p, "grams", 1, 200) && number(p, "pet", 1, 2147483647);
    if (t == "ack")
        return p["ok"].isBool() && number(p, "stock", 0, 2000) && number(p, "grams", 1, 200) &&
               p["reason"].isString() && p["reason"].toString().size() <= 64;
    return false;
}
// 一行一个 JSON，TCP 半包留到下一次 readyRead，坏行交给上层记日志。
QList<QJsonObject> Decoder::take(const QByteArray &data, bool &overflow) {
    overflow = false;
    tail += data;
    QList<QJsonObject> result;
    qsizetype pos;
    while ((pos = tail.indexOf('\n')) >= 0) {
        if (pos > maxFrame) {
            overflow = true;
            break;
        }
        result << QJsonDocument::fromJson(tail.left(pos)).object();
        tail.remove(0, pos + 1);
    }
    if (tail.size() > maxFrame)
        overflow = true;
    if (overflow)
        reset();
    return result;
}
} // namespace Wire

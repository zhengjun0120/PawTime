#pragma once
#include <QByteArray>
#include <QJsonObject>
namespace Wire {
constexpr int port = 46406;
constexpr int maxFrame = 4096;
QJsonObject packet(QString type);
QByteArray line(const QJsonObject &p);
bool number(QJsonObject p, QString key, int low, int high);
bool valid(const QJsonObject &p);
class Decoder {
    QByteArray tail;

public:
    QList<QJsonObject> take(const QByteArray &data, bool &overflow);
    void reset() { tail.clear(); }
};
} // namespace Wire

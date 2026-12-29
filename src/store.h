#pragma once
#include <QDateTime>
#include <QSqlDatabase>
#include <QVariant>
class Store {
    QSqlDatabase db;

public:
    Store();
    ~Store();
    Q_DISABLE_COPY(Store)
    QString error;
    bool open(QString file);
    QSqlDatabase connection() const { return db; }
    bool run(QString sql, QVariantList args = {});
    QList<QVariantList> rows(QString sql, QVariantList args = {}) const;
    QVariant scalar(QString sql, QVariantList args = {}) const;
    bool savePet(int id, QString name, QString breed, double kg);
    bool archive(int id);
    bool savePlan(int id, int pet, QTime time, int grams);
};

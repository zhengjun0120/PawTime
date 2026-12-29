#include "store.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QUuid>
Store::Store() : db(QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString())) {
}
Store::~Store() {
    auto name = db.connectionName();
    db.close();
    db = {};
    QSqlDatabase::removeDatabase(name);
}
bool Store::run(QString sql, QVariantList args) {
    QSqlQuery q(db);
    q.prepare(sql);
    for (auto v : args)
        q.addBindValue(v);
    if (!q.exec()) {
        error = q.lastError().text();
        return false;
    }
    return true;
}
QList<QVariantList> Store::rows(QString sql, QVariantList args) const {
    QSqlQuery q(db);
    q.prepare(sql);
    for (auto v : args)
        q.addBindValue(v);
    QList<QVariantList> result;
    if (!q.exec()) {
        qWarning() << q.lastError();
        return result;
    }
    while (q.next()) {
        QVariantList row;
        for (int i = 0; i < q.record().count(); ++i)
            row << q.value(i);
        result.append(row);
    }
    return result;
}
QVariant Store::scalar(QString sql, QVariantList args) const {
    return rows(sql, args).value(0).value(0);
}
bool Store::open(QString file) {
    db.setDatabaseName(file);
    if (!db.open()) {
        error = db.lastError().text();
        return false;
    }
    if (!run("PRAGMA foreign_keys=ON") || !db.transaction())
        return false;
    for (auto sql : {"CREATE TABLE IF NOT EXISTS pets(id INTEGER PRIMARY KEY,name TEXT NOT "
                     "NULL,breed TEXT,kg REAL CHECK(kg>0),active INTEGER DEFAULT 1)",
                     "CREATE UNIQUE INDEX IF NOT EXISTS nickname ON pets(name) WHERE active=1",
                     "CREATE TABLE IF NOT EXISTS plans(id INTEGER PRIMARY KEY AUTOINCREMENT,pet "
                     "INTEGER REFERENCES pets(id),clock TEXT,grams INTEGER CHECK(grams BETWEEN 1 "
                     "AND 200),enabled INTEGER DEFAULT 1,UNIQUE(pet,clock))",
                     "CREATE TABLE IF NOT EXISTS feeds(seq TEXT PRIMARY KEY,pet INTEGER REFERENCES "
                     "pets(id),nickname TEXT,stamp TEXT,grams INTEGER,source TEXT,result "
                     "TEXT,detail TEXT,slot TEXT UNIQUE)",
                     "CREATE INDEX IF NOT EXISTS bytime ON feeds(stamp)",
                     "CREATE TABLE IF NOT EXISTS samples(stamp TEXT PRIMARY KEY,temp REAL,rh "
                     "INTEGER,stock INTEGER)"})
        if (!run(sql)) {
            db.rollback();
            return false;
        }
    if (!scalar("SELECT count(*) FROM pets").toInt()) {
        if (!savePet(0, "耄耋", "橘猫", 4.6) || !savePet(0, "丑橘", "橘猫", 5.2) ||
            !savePlan(0, 1, QTime(8, 0), 35) || !savePlan(0, 1, QTime(18, 30), 40) ||
            !savePlan(0, 2, QTime(19, 0), 55) || !run("UPDATE plans SET enabled=0")) {
            db.rollback();
            return false;
        }
    }
    if (!run("UPDATE feeds SET result='待核实',detail='程序退出前未收到应答' WHERE "
             "result='等待中'")) {
        db.rollback();
        return false;
    }
    return db.commit();
}
bool Store::savePet(int id, QString name, QString breed, double kg) {
    name = name.trimmed();
    breed = breed.trimmed();
    if (name.isEmpty() || breed.isEmpty() || kg <= 0 || kg > 150)
        return false;
    if (id)
        return run("UPDATE pets SET name=?,breed=?,kg=? WHERE id=?", {name, breed, kg, id});
    return run("INSERT INTO pets(name,breed,kg) VALUES(?,?,?)", {name, breed, kg});
}
bool Store::archive(int id) {
    if (!db.transaction())
        return false;
    if (!run("UPDATE pets SET active=0 WHERE id=?", {id}) ||
        !run("DELETE FROM plans WHERE pet=?", {id})) {
        db.rollback();
        return false;
    }
    return db.commit();
}
bool Store::savePlan(int id, int pet, QTime time, int grams) {
    if (!time.isValid() || !scalar("SELECT active FROM pets WHERE id=?", {pet}).toBool())
        return false;
    auto clock = time.toString("HH:mm");
    if (id)
        return run("UPDATE plans SET pet=?,clock=?,grams=? WHERE id=?", {pet, clock, grams, id});
    return run("INSERT INTO plans(pet,clock,grams) VALUES(?,?,?)", {pet, clock, grams});
}

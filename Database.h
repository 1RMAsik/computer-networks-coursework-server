//
// Created by nik_s on 4/15/2026.
//

#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QtSql>
#include <QSqlDatabase>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonObject>

class Database : public QObject {
    Q_OBJECT
public:
    explicit Database(QObject *parent = nullptr);
    ~Database();

    bool registerUser(const QString &login, const QString &password);
    bool checkAuth(const QString &login, const QString &password);
    void saveMessage(const QString &sender, const QString &target, const QString &text);
    QJsonArray getHistory(const QString &user1, const QString &user2, int limit = 50);

private:
    QSqlDatabase db;
    QString hashPassword(const QString &password);
};

#endif //DATABASE_H

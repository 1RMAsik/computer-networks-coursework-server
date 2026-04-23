//
// Created by nik_s on 4/15/2026.
//

#include "Database.h"
#include <QDateTime>

Database::Database(QObject *parent) : QObject(parent) {

    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("messenger.db");

    if (!db.open()) {
        qDebug() << "Error opening database:" << db.lastError().text();
        return;
    }

    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "login TEXT UNIQUE, "
        "password TEXT NOT NULL)");

    query.exec("CREATE TABLE IF NOT EXISTS messages ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT, "
           "sender TEXT, "
           "target TEXT, "
           "text TEXT, "
           "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP)");
}

Database::~Database() {
    db.close();
}

QString Database::hashPassword(const QString &password) {
    return QString(QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool Database::registerUser(const QString &login, const QString &password) {
    QSqlQuery query;
    query.prepare("INSERT INTO users (login, password) VALUES (:login, :password)");
    query.bindValue(":login", login);
    query.bindValue(":password", hashPassword(password));

    return query.exec();
}

bool Database::checkAuth(const QString &login, const QString &password) {
    QSqlQuery query;
    query.prepare("SELECT password FROM users WHERE login = :login");
    query.bindValue(":login", login);

    if (query.exec() && query.next()) {
        QString storedHash = query.value(0).toString();
        return storedHash == hashPassword(password);
    }
    return false;
}

void Database::saveMessage(const QString &sender, const QString &target, const QString &text) {
    QSqlQuery query;
    query.prepare("INSERT INTO messages (sender, target, text) VALUES (:sender, :target, :text)");
    query.bindValue(":sender", sender);
    query.bindValue(":target", target);
    query.bindValue(":text", text);
    query.exec();
}

QJsonArray Database::getHistory(const QString &user1, const QString &user2, int limit) {
    QJsonArray historyArray;
    QSqlQuery query;

    if (user2 == "ALL") {

        query.prepare("SELECT sender, text, timestamp FROM (SELECT * FROM messages WHERE target = 'ALL' ORDER BY id DESC LIMIT :limit) ORDER BY id ASC");
    } else {
        query.prepare("SELECT sender, text, timestamp FROM (SELECT * FROM messages WHERE (sender = :u1 AND target = :u2) OR (sender = :u2 AND target = :u1) ORDER BY id DESC LIMIT :limit) ORDER BY id ASC");
        query.bindValue(":u1", user1);
        query.bindValue(":u2", user2);
    }

    query.bindValue(":limit", limit);

    if (query.exec()) {
        while (query.next()) {
            QJsonObject msgObj;
            msgObj["sender"] = query.value("sender").toString();
            msgObj["text"] = query.value("text").toString();
            msgObj["time"] = query.value("timestamp").toDateTime().toLocalTime().toString("HH:mm");
            historyArray.append(msgObj);
        }
    }
    return historyArray;
}
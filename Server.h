//
// Created by nik_s on 4/14/2026.
//

#ifndef SERVER_H
#define SERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMap>
#include <QJsonObject>
#include <QJsonDocument>
#include <QList>
#include "Database.h"

class Server : public QObject {
    Q_OBJECT
public:
    explicit Server(QObject *parent = nullptr);
    void startServer();
    signals:
    void logMessage(const QString &msg);

private slots:
    void onNewConnection();
    void onReadyRead();
    void onClientDisconnected();



private:
    void broadcast(const QJsonObject &message);

    QTcpServer *tcpServer;

    QMap<QTcpSocket*, QString> clients;
    Database *db;
    QMap<QTcpSocket*, QByteArray> clientBuffers;
};



#endif //SERVER_H

#include "Server.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonArray>

Server::Server(QObject *parent) : QObject(parent) {
    tcpServer = new QTcpServer(this);
    db = new Database(this);

    connect(tcpServer, &QTcpServer::newConnection, this, &Server::onNewConnection);

}

void Server::startServer() {
    if (tcpServer->listen(QHostAddress::Any, 1234)) {
        emit logMessage( "Server started");
    } else {
        emit logMessage("Server error:" + tcpServer->errorString());
    }
}

void Server::onNewConnection() {
    QTcpSocket *clientSocket = tcpServer->nextPendingConnection();
    clients.insert(clientSocket, "");

    connect(clientSocket, &QTcpSocket::readyRead, this, &Server::onReadyRead);
    connect(clientSocket, &QTcpSocket::disconnected, this, &Server::onClientDisconnected);

    emit logMessage( "Client connected:" + clientSocket->peerAddress().toString());
}

void Server::onReadyRead() {
    QTcpSocket *clientSocket = qobject_cast<QTcpSocket*>(sender());
    if (!clientSocket) return;

    clientBuffers[clientSocket].append(clientSocket->readAll());

    // 2. Обрабатываем данные, пока в его буфере есть символ переноса строки
    while (clientBuffers[clientSocket].contains('\n')) {
        int newlineIndex = clientBuffers[clientSocket].indexOf('\n');
        QByteArray packet = clientBuffers[clientSocket].left(newlineIndex);
        clientBuffers[clientSocket].remove(0, newlineIndex + 1);

        if (packet.trimmed().isEmpty()) continue;

        QJsonParseError parseError;
        QJsonDocument jsonDoc = QJsonDocument::fromJson(packet, &parseError);

        if (parseError.error != QJsonParseError::NoError || !jsonDoc.isObject()) {
            continue;
        }

        QJsonObject jsonObj = jsonDoc.object();
        QString type = jsonObj["type"].toString();

        if (type == "register") {
            QString login = jsonObj["login"].toString();
            QString password = jsonObj["password"].toString();

            QJsonObject response;
            response["type"] = "register_result";

            if (db->registerUser(login, password)) {
                response["status"] = "success";
                emit logMessage("Система | Зарегистрирован новый пользователь: " + login);
            } else {
                response["status"] = "error";
                response["message"] = "Логин уже занят чел...";
                emit logMessage("Система | Ошибка регистрации логина: " + login);
            }

            QJsonDocument doc(response);
            clientSocket->write(doc.toJson(QJsonDocument::Compact) + "\n");
        }

        else if (type == "auth") {
            QString login = jsonObj["login"].toString();
            QString password = jsonObj["password"].toString();

            QJsonObject response;
            response["type"] = "auth_result";


            clients[clientSocket] = login;
            emit logMessage("Система | Пользователь вошел:" + login);

            if (db->checkAuth(login, password)) {
                response["status"] = "success";
                clients[clientSocket] = login;
                emit logMessage("Система | Успешно зашел: " + login);

                QJsonDocument doc(response);
                clientSocket->write(doc.toJson(QJsonDocument::Compact) + "\n");

                QJsonObject statusMsg;
                statusMsg["type"] = "status";
                statusMsg["user"] = login;
                statusMsg["status"] = "online";
                broadcast(statusMsg);
                QJsonArray onlineUsers;
                for (const QString &user : clients.values()) {
                    if (!user.isEmpty()) {
                        onlineUsers.append(user);
                    }
                }

                QJsonObject listMsg;
                listMsg["type"] = "online_list";
                listMsg["users"] = onlineUsers;

                QJsonDocument docList(listMsg);
                clientSocket->write(docList.toJson(QJsonDocument::Compact) + "\n");

            } else {
                response["status"] = "error";
                response["message"] = "Неверный логин или пароль";
                emit logMessage("Система | Неудачная попытка входа: " + login);

                QJsonDocument doc(response);
                clientSocket->write(doc.toJson(QJsonDocument::Compact) + "\n");
            }

        } else if (type == "message") {
            QString senderLogin = clients.value(clientSocket);
            if (senderLogin.isEmpty()) return;

            QString text = jsonObj["text"].toString();
            emit logMessage("Чат | " + senderLogin + ": " + text);


            db->saveMessage(senderLogin, "ALL", text);

            QJsonObject chatMsg;
            chatMsg["type"] = "message";
            chatMsg["sender"] = senderLogin;
            chatMsg["text"] = text;
            chatMsg["time"] = QTime::currentTime().toString("HH:mm");
            broadcast(chatMsg);

        }else if (type == "private_message") {
            QString senderLogin = clients.value(clientSocket);
            if (senderLogin.isEmpty()) return;

            QString targetLogin = jsonObj["target"].toString();
            QString text = jsonObj["text"].toString();

            // 1. Ищем сокет получателя в нашем QMap
            QTcpSocket *targetSocket = clients.key(targetLogin, nullptr);

            QJsonObject pmMsg;
            pmMsg["type"] = "private_message";
            pmMsg["sender"] = senderLogin;
            pmMsg["target"] = targetLogin;
            pmMsg["text"] = text;
            pmMsg["time"] = QTime::currentTime().toString("HH:mm");

            QJsonDocument doc(pmMsg);
            QByteArray bytes = doc.toJson(QJsonDocument::Compact) + "\n";

            db->saveMessage(senderLogin, targetLogin, text);

            if (targetSocket) {
                targetSocket->write(bytes);
                emit logMessage("ЛС | " + senderLogin + " -> " + targetLogin + ": " + text);

                // 3. ОБЯЗАТЕЛЬНО отправляем копию обратно отправителю,
                // чтобы сообщение появилось и в его окне чата!
                if (clientSocket != targetSocket) {
                    clientSocket->write(bytes);
                }
            } else {
                // Если пользователь успел выйти
                QJsonObject errorMsg;
                errorMsg["type"] = "error";
                errorMsg["message"] = "Пользователь " + targetLogin + " не в сети.";
                QJsonDocument errDoc(errorMsg);
                clientSocket->write(errDoc.toJson(QJsonDocument::Compact) + "\n");
            }
        } else if (type == "typing") {
            QString senderLogin = clients.value(clientSocket);
            QString targetLogin = jsonObj["target"].toString(); // Кому печатают
            QTcpSocket *targetSocket = clients.key(targetLogin, nullptr);

            if (targetSocket && targetSocket != clientSocket) {
                QJsonObject typeMsg;
                typeMsg["type"] = "typing";
                typeMsg["sender"] = senderLogin;
                typeMsg["target"] = targetLogin;
                QJsonDocument doc(typeMsg);
                targetSocket->write(doc.toJson(QJsonDocument::Compact) + "\n");
            }
        }
        else if (type == "get_history") {
            QString senderLogin = clients.value(clientSocket);
            if (senderLogin.isEmpty()) return;

            QString target = jsonObj["target"].toString(); // Читаем, какую вкладку просит клиент

            QJsonObject response;
            response["type"] = "history";
            response["target"] = target; // Отправляем обратно, чтобы клиент понял, в какую вкладку это писать
            response["messages"] = db->getHistory(senderLogin, target, 50);

            QJsonDocument doc(response);
            clientSocket->write(doc.toJson(QJsonDocument::Compact) + "\n");
        } else {
            emit logMessage("Система | Неизвестный тип пакета: " + type);
        }
    }
}

void Server::onClientDisconnected() {
    QTcpSocket *clientSocket = qobject_cast<QTcpSocket*>(sender());
    if (!clientSocket) return;

    QString login = clients.value(clientSocket);

    clients.remove(clientSocket);
    clientBuffers.remove(clientSocket);

    if (!login.isEmpty()) {
        emit logMessage( "Client disconnected:" + login);

        QJsonObject statusMsg;
        statusMsg["type"] = "status";
        statusMsg["user"] = login;
        statusMsg["status"] = "offline";
        broadcast(statusMsg);
    }

}

void Server::broadcast(const QJsonObject &message) {
    QJsonDocument doc(message);
    QByteArray bytes = doc.toJson(QJsonDocument::Compact) + "\n";

    for (QTcpSocket *socket : clients.keys()) {
        if (!clients.value(socket).isEmpty()) {
            socket->write(bytes);
        }
    }
}
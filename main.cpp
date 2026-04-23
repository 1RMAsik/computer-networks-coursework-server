#include <QApplication>
#include "Server.h"
#include "MainWindow.h"

int main(int argc, char *argv[]) {

    QApplication a(argc, argv);

    MainWindow window;
    Server server;

    QObject::connect(&server, &Server::logMessage, &window, &MainWindow::appendLog);

    window.show();
    server.startServer();

    return a.exec();
}
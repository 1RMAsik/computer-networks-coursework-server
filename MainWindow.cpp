//
// Created by nik_s on 4/15/2026.
//
#include "MainWindow.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("ICQ Server Control Panel");
    resize(500, 400);

    logConsole = new QTextEdit(this);
    logConsole->setReadOnly(true);


    setCentralWidget(logConsole);
}

void MainWindow::appendLog(const QString &msg) {
    logConsole->append(msg);
}
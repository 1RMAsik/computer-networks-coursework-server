//
// Created by nik_s on 4/15/2026.
//

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>


class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

public slots:
    void appendLog(const QString &msg);

private:
    QTextEdit *logConsole;
};

#endif

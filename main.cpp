#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    // 强制设定主窗口大小（符合 800x600 的需求）
    w.setFixedSize(800, 600);
    w.show();
    return a.exec();
}
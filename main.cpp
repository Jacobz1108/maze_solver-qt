#include <QApplication>
#include <ctime>
#include <cstdlib>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("迷宫求解系统");
    app.setApplicationVersion("1.0");

    // 初始化随机数种子（迷宫生成需要）
    srand((unsigned int)time(nullptr));

    MainWindow window;
    window.show();

    return app.exec();
}

#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("MCU Serial Assistant");
    QApplication::setOrganizationName("Codex");

    MainWindow window;
    window.show();

    return app.exec();
}

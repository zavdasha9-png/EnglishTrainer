#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QApplication::setOrganizationName("EnglishTrainer");
    QApplication::setApplicationName("English Trainer");

    MainWindow window;
    window.show();

    return app.exec();
}
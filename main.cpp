#include "mainwindow.h"
#include <QApplication>
#include <QLocale>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Set application metadata
    QApplication::setApplicationName("StatMathApp");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("StatMath");

    // Set locale for proper number formatting
    QLocale::setDefault(QLocale::C);

    MainWindow w;
    w.show();

    return a.exec();
}

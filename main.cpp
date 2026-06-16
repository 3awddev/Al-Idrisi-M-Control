#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include <QSettings>
#include <QDir>
#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setOrganizationName("AlIdrisi");
    app.setApplicationName("M1Control");
    app.setApplicationVersion("1.0.0");

    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette lightPalette;
    lightPalette.setColor(QPalette::Window,          QColor(255, 255, 255));
    lightPalette.setColor(QPalette::WindowText,       QColor(0, 0, 0));
    lightPalette.setColor(QPalette::Base,             QColor(255, 255, 255));
    lightPalette.setColor(QPalette::AlternateBase,    QColor(245, 245, 245));
    lightPalette.setColor(QPalette::ToolTipBase,      QColor(255, 255, 220));
    lightPalette.setColor(QPalette::ToolTipText,      QColor(0, 0, 0));
    lightPalette.setColor(QPalette::Text,             QColor(0, 0, 0));
    lightPalette.setColor(QPalette::Button,           QColor(240, 240, 240));
    lightPalette.setColor(QPalette::ButtonText,       QColor(0, 0, 0));
    lightPalette.setColor(QPalette::BrightText,       QColor(255, 0, 0));
    lightPalette.setColor(QPalette::Link,             QColor(42, 130, 218));
    lightPalette.setColor(QPalette::Highlight,        QColor(42, 130, 218));
    lightPalette.setColor(QPalette::HighlightedText,  QColor(255, 255, 255));
    app.setPalette(lightPalette);

    QDir().mkpath("logs");

    MainWindow mainWindow;
    mainWindow.show();

    return app.exec();
}

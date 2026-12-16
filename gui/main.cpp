#include <QApplication>
#include <QFile>
#include <QIcon>
#include "MainWindow.h"
#include "widgets/UiKit.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("PARADOX FILES");
    app.setWindowIcon(QIcon(":/assets/icons/paradox.png"));

    Kit::loadFonts();
    QFile style(":/assets/styles/paradox.qss");
    if (style.open(QFile::ReadOnly | QFile::Text)) {
        app.setStyleSheet(QString::fromUtf8(style.readAll()));
    }

    MainWindow window;
    window.showMaximized();
    return app.exec();
}
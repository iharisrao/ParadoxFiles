#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QTextStream>
#include <QTime>
#include "MainWindow.h"
#include "widgets/UiKit.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace
{
    const double DESIGN_WIDTH = 1280.0;
    const double DESIGN_HEIGHT = 920.0;
    const double SMALLEST_SCALE = 0.7;

    QString logPath;

    void writeLog(QtMsgType type, const QMessageLogContext&, const QString& message)
    {
        const char* level = "INFO";
        if (type == QtDebugMsg) {
            level = "DEBUG";
        } else if (type == QtWarningMsg) {
            level = "WARNING";
        } else if (type == QtCriticalMsg) {
            level = "CRITICAL";
        } else if (type == QtFatalMsg) {
            level = "FATAL";
        }
        QFile file(logPath);
        if (file.open(QFile::Append | QFile::Text)) {
            QTextStream out(&file);
            out << QTime::currentTime().toString("HH:mm:ss") << "  " << level << "  " << message << "\n";
        }
    }

    double fitScale()
    {
#ifdef _WIN32
        RECT area;
        if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0)) {
            UINT dpi = GetDpiForSystem();
            double toLogical = 96.0 / (dpi == 0 ? 96.0 : static_cast<double>(dpi));
            double width = (area.right - area.left) * toLogical;
            double height = (area.bottom - area.top) * toLogical;
            double scale = qMin(1.0, qMin(width / DESIGN_WIDTH, height / DESIGN_HEIGHT));
            return qMax(SMALLEST_SCALE, scale);
        }
#endif
        return 1.0;
    }
}

int main(int argc, char* argv[])
{
    logPath = QFileInfo(QString::fromLocal8Bit(argv[0])).absolutePath() + "/paradox_log.txt";
    QFile::remove(logPath);
    qInstallMessageHandler(writeLog);

    double scale = 1.0;
    if (!qEnvironmentVariableIsSet("QT_SCALE_FACTOR")) {
        scale = fitScale();
        qputenv("QT_SCALE_FACTOR", QByteArray::number(scale, 'f', 3));
    }

    QApplication app(argc, argv);
    app.setApplicationName("PARADOX FILES");
    app.setWindowIcon(QIcon(":/assets/icons/paradox.png"));
    qInfo("Application started from %s", qPrintable(QCoreApplication::applicationDirPath()));
    qInfo("UI scale %.3f", scale);

    Kit::loadFonts();
    QFile style(":/assets/styles/paradox.qss");
    if (style.open(QFile::ReadOnly | QFile::Text)) {
        app.setStyleSheet(QString::fromUtf8(style.readAll()));
        qInfo("Style sheet loaded.");
    } else {
        qWarning("Style sheet not found in resources.");
    }

    MainWindow window;
    window.showMaximized();
    qInfo("Main window shown.");
    return app.exec();
}

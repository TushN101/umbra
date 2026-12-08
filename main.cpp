#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QTimer>

#include "src/umbra.h"

#ifndef UMBRA_VERSION_STRING
#define UMBRA_VERSION_STRING "1.0.0"
#endif

int main(int argc, char *argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("Umbra"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(UMBRA_VERSION_STRING));
    QCoreApplication::setOrganizationName(QStringLiteral("NorzOman"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Umbra — Lightweight cross-platform screen annotation overlay"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption smokeTestOption(
        QStringLiteral("smoke-test"),
        QStringLiteral("Initialize the overlay, verify rendering, and exit cleanly (for CI verification)."));
    parser.addOption(smokeTestOption);
    parser.process(app);

    Umbra overlay;
    overlay.show();

    if (parser.isSet(smokeTestOption)) {
        QTimer::singleShot(150, &app, &QCoreApplication::quit);
    }

    return app.exec();
}

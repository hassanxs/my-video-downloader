#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QIcon>
#include <QUrl>
#include <QQmlError>
#include <QtGlobal>
#include <cstdio>

static void messageHandler(QtMsgType, const QMessageLogContext &, const QString &msg)
{
    fprintf(stderr, "%s\n", qPrintable(msg));
    fflush(stderr);
}

int main(int argc, char *argv[])
{
    qInstallMessageHandler(messageHandler);

    QGuiApplication::setApplicationName(QStringLiteral("My Video Downloader"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("My Video Downloader"));
    QGuiApplication::setOrganizationName(QStringLiteral("hassanxs"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    QGuiApplication app(argc, argv);
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/MyVideoDownloader/resources/icons/app-icon.svg")));

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, [](const QList<QQmlError> &warnings) {
        for (const QQmlError &w : warnings)
            fprintf(stderr, "QML: %s\n", qPrintable(w.toString()));
    });

    const QUrl url(QStringLiteral("qrc:/qt/qml/MyVideoDownloader/qml/Main.qml"));
    engine.load(url);
    if (engine.rootObjects().isEmpty()) {
        fprintf(stderr, "Failed to load %s\n", qPrintable(url.toString()));
        return -1;
    }

    return app.exec();
}

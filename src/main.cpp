#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QIcon>
#include <QUrl>
#include <QQmlError>
#include <QQmlContext>
#include <QQmlEngine>
#include <qqml.h>
#include <QQuickStyle>
#include <QtGlobal>
#include <QStandardPaths>
#include <QDir>
#include <QTimer>
#include <QClipboard>
#include <cstdio>

#include "core/Settings.h"
#include "core/Database.h"
#include "core/DownloadManager.h"
#include "core/DownloadItem.h"
#include "core/DownloadListModel.h"
#include "core/MediaProxyModel.h"
#include "core/FolderBrowser.h"
#include "core/SubscriptionManager.h"
#include "core/FfmpegProvisioner.h"
#include "core/YtdlpProvisioner.h"
#include "AppActions.h"

static void messageHandler(QtMsgType, const QMessageLogContext &, const QString &msg)
{
    fprintf(stderr, "%s\n", qPrintable(msg));
    fflush(stderr);
}

int main(int argc, char *argv[])
{
    qInstallMessageHandler(messageHandler);

    // Use the non-native Basic style so custom backgrounds/indicators work.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QGuiApplication::setApplicationName(QStringLiteral("My Video Downloader"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("My Video Downloader"));
    QGuiApplication::setOrganizationName(QStringLiteral("hassanxs"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.2.0"));

    QGuiApplication app(argc, argv);
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/MyVideoDownloader/resources/icons/app-icon.svg")));

    // --- Core services -------------------------------------------------------
    Settings settings;
    Database database;
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    database.open(dataDir + QStringLiteral("/library.db"));

    FfmpegProvisioner ffmpegProvisioner(&settings);
    YtdlpProvisioner ytdlpProvisioner(&settings);

    DownloadManager manager(&settings, &database, &ytdlpProvisioner);
    SubscriptionManager subscriptionManager(&settings, &database, &manager);
    DownloadListModel model(&manager);
    MediaProxyModel mediaProxy;
    mediaProxy.setSourceModel(&model);
    manager.loadPersisted();

    AppActions appActions;

    // --- Engine --------------------------------------------------------------
    QQmlApplicationEngine engine;
    QObject::connect(&settings, &Settings::languageChanged, &engine,
                     [&engine]() { engine.retranslate(); });
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    engine.rootContext()->setContextProperty(QStringLiteral("downloadManager"), &manager);
    engine.rootContext()->setContextProperty(QStringLiteral("downloadModel"), &model);
    engine.rootContext()->setContextProperty(QStringLiteral("mediaProxy"), &mediaProxy);
    engine.rootContext()->setContextProperty(QStringLiteral("subscriptionManager"), &subscriptionManager);
    engine.rootContext()->setContextProperty(QStringLiteral("ffmpegProvisioner"), &ffmpegProvisioner);
    engine.rootContext()->setContextProperty(QStringLiteral("ytdlpProvisioner"), &ytdlpProvisioner);
    engine.rootContext()->setContextProperty(QStringLiteral("clipboard"),
                                             QGuiApplication::clipboard());
    engine.rootContext()->setContextProperty(QStringLiteral("appActions"), &appActions);

    qmlRegisterType<FolderBrowser>("MyVideoDownloader", 1, 0, "FolderBrowser");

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

    // --- Headless autopilot (used by local tests; not needed in production) --
    QString autoUrl;
    QString ytdlpUrl;
    QString subscribeUrl;
    int quitAfterSeconds = 0;
    bool provisionFfmpeg = false;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("--url") && i + 1 < argc)
            autoUrl = QString::fromLocal8Bit(argv[++i]);
        else if (arg == QLatin1String("--subscribe") && i + 1 < argc)
            subscribeUrl = QString::fromLocal8Bit(argv[++i]);
        else if (arg == QLatin1String("--ytdlp") && i + 1 < argc)
            ytdlpUrl = QString::fromLocal8Bit(argv[++i]);
        else if (arg == QLatin1String("--quit-after") && i + 1 < argc)
            quitAfterSeconds = QString::fromLocal8Bit(argv[++i]).toInt();
        else if (arg == QLatin1String("--provision-ffmpeg"))
            provisionFfmpeg = true;
    }
    if (provisionFfmpeg) {
        QObject::connect(&ffmpegProvisioner, &FfmpegProvisioner::finished,
                         [](bool ok, const QString &path, const QString &error) {
            fprintf(stderr, "PROVISION finished ok=%d path=%s error=%s\n",
                    ok ? 1 : 0, qPrintable(path), qPrintable(error));
        });
        QTimer::singleShot(500, &ffmpegProvisioner,
                           &FfmpegProvisioner::downloadAndInstall);
    }
    if (!autoUrl.isEmpty() || !ytdlpUrl.isEmpty()) {
        QObject::connect(&manager, &DownloadManager::itemAdded, &manager,
                         [](DownloadItem *item) {
            fprintf(stderr, "AUTOTEST added: %s | quality=%s | format=%s | file=%s\n",
                    qPrintable(item->title()), qPrintable(item->quality()),
                    qPrintable(item->format()), qPrintable(item->fileName()));
        });
        QObject::connect(&manager, &DownloadManager::toast, &manager,
                         [](const QString &title, const QString &message, const QString &type) {
            fprintf(stderr, "AUTOTEST toast[%s]: %s | %s\n",
                    qPrintable(type), qPrintable(title), qPrintable(message));
        });
        QTimer::singleShot(400, &manager, [&, autoUrl]() { manager.pasteUrl(autoUrl); });
    }
    if (!ytdlpUrl.isEmpty())
        QTimer::singleShot(500, &manager, [&, ytdlpUrl]() { manager.resolveWithYtdlp(ytdlpUrl); });
    if (!subscribeUrl.isEmpty()) {
        QTimer::singleShot(600, &subscriptionManager, [&, subscribeUrl]() {
            subscriptionManager.add(subscribeUrl);
            const QVariantList items = subscriptionManager.list();
            if (!items.isEmpty())
                subscriptionManager.checkNow(items.first().toMap().value(QStringLiteral("id")).toString());
        });
    }
    if (quitAfterSeconds > 0)
        QTimer::singleShot(quitAfterSeconds * 1000, &app, &QGuiApplication::quit);

    return app.exec();
}

#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include <QUrl>
#include <QSet>

#include "DownloadItem.h"

class DownloadItem;
class DownloadTask;
class Settings;
class Database;
class YouTubeEngine;
class ParserRegistry;
class FfmpegTask;
class MediaPipeline;
class YtdlpProvisioner;
class YtdlpParser;
class QNetworkAccessManager;

class DownloadManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY itemsChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY itemsChanged)
public:
    explicit DownloadManager(Settings *settings, Database *database,
                             YtdlpProvisioner *ytdlp = nullptr,
                             QObject *parent = nullptr);
    ~DownloadManager() override;

    int count() const { return m_items.size(); }
    int activeCount() const;

    QList<DownloadItem*> items() const { return m_items; }
    DownloadItem *find(const QString &id) const;

    Q_INVOKABLE void pasteUrl(const QString &url);
    Q_INVOKABLE bool supportsUrl(const QString &url) const;
    Q_INVOKABLE void resolveWithYtdlp(const QString &url);
    Q_INVOKABLE void pause(const QString &id);
    Q_INVOKABLE void resume(const QString &id);
    Q_INVOKABLE void cancel(const QString &id);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void redownload(const QString &id);
    Q_INVOKABLE void openFolder(const QString &id);
    Q_INVOKABLE void openFile(const QString &id);
    Q_INVOKABLE void openDownloadFolder();
    Q_INVOKABLE DownloadItem *itemById(const QString &id) const { return find(id); }
    Q_INVOKABLE void clearFinished();
    Q_INVOKABLE void convert(const QString &id, const QString &format);
    Q_INVOKABLE void embedSubtitles(const QString &id, const QString &subtitleUrl);

    // Client-side daily limits (no licensing, just a local cap).
    Q_INVOKABLE int itemsToday() const { return m_itemsToday; }
    Q_INVOKABLE qint64 bytesToday() const { return m_bytesToday; }
    Q_INVOKABLE void resetUsage();
    Q_INVOKABLE bool dailyLimitReached();

    bool loadPersisted();
    void saveAll();

signals:
    void itemsChanged();
    void itemAdded(DownloadItem *item);
    void itemRemoved(const QString &id);
    void itemChanged(DownloadItem *item);
    void toast(const QString &title, const QString &message, const QString &type);

private slots:
    void onTaskFinished(DownloadTask *task);
    void onTaskFailed(DownloadTask *task, const QString &error);
    void onTaskProgress(DownloadTask *task);
    void scheduleNext();
    void onYouTubeResolved(const QString &videoId, const QString &title, const QString &author,
                           qint64 durationSeconds, const QString &thumbnail,
                           const QString &directUrl, const QString &mimeType,
                           const QString &qualityLabel, const QString &container,
                           const QString &captionUrl = QString());
    void onYouTubeFailed(const QString &videoId, const QString &error);
    void onYouTubeAdaptive(const QString &videoId, const QString &title, const QString &author,
                           qint64 durationSeconds, const QString &thumbnail,
                           const QString &videoUrl, const QString &audioUrl,
                           const QString &qualityLabel, const QString &container,
                           const QString &captionUrl = QString());
    void onParserResolved(const QString &serviceId, const QUrl &source, const QString &title,
                          const QString &author, const QString &thumbnail, const QString &directUrl,
                          const QString &mimeType, const QString &quality, const QString &container,
                          const QString &headers = QString(), const QString &audioUrl = QString());
    void onParserFailed(const QString &serviceId, const QUrl &source, const QString &error);
    void onFfmpegFinished(FfmpegTask *task);
    void onFfmpegFailed(FfmpegTask *task, const QString &error);
    void onPipelineFinished(bool ok, const QString &error);

private:
    DownloadTask *createTask(DownloadItem *item);
    DownloadItem *enqueue(const QString &url, const QString &title, const QString &format,
                          const QString &quality,
                          DownloadItem::StreamType streamType = DownloadItem::Progressive,
                          qint64 durationSeconds = 0,
                          const QString &headers = QString(),
                          const QString &thumbnailUrl = QString(),
                          const QString &author = QString(),
                          const QString &serviceId = QString());
    QString uniqueFileName(const QString &folder, const QString &name) const;
    void setupParsers();
    void applyProxy();
    bool canEnqueue();
    void rollUsageIfNeeded();
    void recordFinishedBytes(DownloadItem *item);
    void saveUsage() const;

    Settings *m_settings = nullptr;
    Database *m_database = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    YouTubeEngine *m_youtube = nullptr;
    ParserRegistry *m_parsers = nullptr;
    YtdlpProvisioner *m_ytdlp = nullptr;
    YtdlpParser *m_ytdlpParser = nullptr;
    MediaPipeline *m_pipeline = nullptr;
    QString m_pipelineItemId;
    QString m_pipelineOutputPath;
    QString m_pipelineInputPath;
    QString m_pipelineSidecarPath;
    bool m_embedAfterSidecar = false;
    int m_itemsToday = 0;
    qint64 m_bytesToday = 0;
    QString m_usageDate;
    QSet<QString> m_countedItems;
    QList<DownloadItem*> m_items;
    QList<DownloadTask*> m_tasks;
    QList<FfmpegTask*> m_ffmpegTasks;
};

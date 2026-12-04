#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

// Resolves a YouTube watch/shorts URL to a direct media URL using the public
// InnerTube `player` endpoint (ANDROID/IOS client contexts).
class YouTubeEngine : public QObject
{
    Q_OBJECT
public:
    explicit YouTubeEngine(QNetworkAccessManager *nam, QObject *parent = nullptr);

    static QString extractVideoId(const QString &url);
    Q_INVOKABLE bool isYouTubeUrl(const QString &url) const;
    Q_INVOKABLE void resolve(const QString &url);

    // Client contexts (mirrors the reference app's client list).
    struct ClientContext {
        QString name;
        QString version;
        QString apiKey;
        QString androidSdk;   // empty = not Android
        QString deviceModel;  // empty = not iOS
        QString clientScreen; // e.g. EMBED
    };
    static QList<ClientContext> defaultContexts();

signals:
    void resolved(const QString &videoId,
                  const QString &title,
                  const QString &author,
                  qint64 durationSeconds,
                  const QString &thumbnail,
                  const QString &directUrl,
                  const QString &mimeType,
                  const QString &qualityLabel,
                  const QString &container,
                  const QString &captionUrl = QString());
    void resolvedAdaptive(const QString &videoId,
                          const QString &title,
                          const QString &author,
                          qint64 durationSeconds,
                          const QString &thumbnail,
                          const QString &videoUrl,
                          const QString &audioUrl,
                          const QString &qualityLabel,
                          const QString &container,
                          const QString &captionUrl = QString());
    void failed(const QString &videoId, const QString &error);

private slots:
    void onPlayerFinished();

private:
    void fetchPlayer(const QString &videoId, const ClientContext &ctx, int attempt);
    void emitResolved(const QString &videoId, const QJsonObject &player, const QUrl &directUrl,
                      const QString &mime, const QString &quality, const QString &container);
    static QString defaultCaptionUrl(const QJsonObject &player);
    void tryNextContext(const QString &videoId, int attempt);

    QNetworkAccessManager *m_nam = nullptr;
    QString m_pendingVideoId;
    int m_attempt = 0;
    QString m_lastError;
};

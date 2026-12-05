#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

// Resolves a YouTube watch/shorts URL to direct media URLs using the public
// InnerTube `player` endpoint. Several client contexts are queried in parallel
// and the highest-resolution result wins — mobile clients routinely expose
// 4K/8K that web clients hide behind signature challenges.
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
        QString userAgent;    // empty = use default
        QString clientNameHeader; // X-YouTube-Client-Name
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
    struct Candidate {
        int pixels = 0;
        bool muxed = false;
        QString videoUrl;
        QString audioUrl;
        QString mime;
        QString qualityLabel;
        QString container;
        QString title;
        QString author;
        qint64 durationSeconds = 0;
        QString thumbnail;
        QString captionUrl;
    };

    void fetchPlayer(const QString &videoId, const ClientContext &ctx, int index);
    void handlePlayerResponse(const QString &videoId, int index, const QByteArray &data,
                              const QString &networkError);
    Candidate bestCandidateForPlayer(const QJsonObject &player) const;
    void finishResolution(const QString &videoId);
    static QString defaultCaptionUrl(const QJsonObject &player);
    static QString commonString(const QJsonObject &player, const char *key);

    QNetworkAccessManager *m_nam = nullptr;
    QString m_pendingVideoId;
    int m_pending = 0;
    int m_total = 0;
    Candidate m_best;
    QString m_lastError;
    bool m_haveResult = false;
};

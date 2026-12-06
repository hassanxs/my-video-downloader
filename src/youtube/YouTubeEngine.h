#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QJsonObject>

class QNetworkAccessManager;

// Resolves a YouTube watch/shorts URL to direct media URLs using InnerTube.
//
// The working recipe mirrors what desktop downloaders actually send:
//  * fetch the watch page once for `signatureTimestamp` + `visitorData`,
//  * query TV / visionOS / mobile-web clients (Android is now SABR-only for
//    many videos and returns unusable streams),
//  * send per-client Origin / X-YouTube-Client-* / User-Agent headers,
//  * keep the highest-resolution candidate across all clients.
class YouTubeEngine : public QObject
{
    Q_OBJECT
public:
    explicit YouTubeEngine(QNetworkAccessManager *nam, QObject *parent = nullptr);

    static QString extractVideoId(const QString &url);
    Q_INVOKABLE bool isYouTubeUrl(const QString &url) const;
    Q_INVOKABLE void resolve(const QString &url);

    struct ClientContext {
        QString name;
        QString version;
        QString apiKey;
        QString androidSdk;
        QString deviceMake;
        QString deviceModel;
        QString osName;
        QString osVersion;
        QString clientScreen;
        QString userAgent;
        QString clientNameHeader;
        bool embedded; // add thirdParty.embedUrl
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
    void onWatchPageFinished();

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

    void fetchWatchPage(const QString &videoId);
    void startClientQueries(const QString &videoId);
    void fetchPlayer(const QString &videoId, const ClientContext &ctx, int index);
    void handlePlayerResponse(const QString &videoId, int index, const QByteArray &data,
                              const QString &networkError);
    Candidate bestCandidateForPlayer(const QJsonObject &player) const;
    void finishResolution(const QString &videoId);
    static QString defaultCaptionUrl(const QJsonObject &player);

    QNetworkAccessManager *m_nam = nullptr;
    QString m_pendingVideoId;
    int m_pending = 0;
    Candidate m_best;
    QString m_lastError;
    bool m_haveResult = false;
    qint64 m_signatureTimestamp = 0;
    QString m_visitorData;
};

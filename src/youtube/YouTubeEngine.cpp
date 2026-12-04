#include "YouTubeEngine.h"

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QRegularExpression>
#include <QDateTime>

YouTubeEngine::YouTubeEngine(QNetworkAccessManager *nam, QObject *parent)
    : QObject(parent)
    , m_nam(nam)
{
}

QList<YouTubeEngine::ClientContext> YouTubeEngine::defaultContexts()
{
    return {
        { QStringLiteral("ANDROID"), QStringLiteral("20.10.38"),
          QStringLiteral("AIzaSyA8eiZmM1FaDVjRy-df2KTyQ_vz_yYM39w"),
          QStringLiteral("30"), QString(), QStringLiteral("EMBED") },
        { QStringLiteral("IOS"), QStringLiteral("20.10.4"),
          QStringLiteral("AIzaSyB-63vPrdThhKuerbB2N_l70fzfj_9tL1Q"),
          QString(), QStringLiteral("iPhone14,3"), QString() },
        { QStringLiteral("MWEB"), QStringLiteral("2.20240101.01.00"),
          QStringLiteral("AIzaSyAO_FJ2SlqU8Q4STEHLGCw_wW9YqZZS6T8"),
          QString(), QString(), QString() },
    };
}

QString YouTubeEngine::extractVideoId(const QString &url)
{
    const QUrl u(url.trimmed());
    if (!u.isValid())
        return QString();

    const QString host = u.host();
    const bool isYoutube = host.endsWith(QStringLiteral("youtube.com"))
                           || host.endsWith(QStringLiteral("youtu.be"))
                           || host.endsWith(QStringLiteral("youtube-nocookie.com"));
    if (!isYoutube)
        return QString();

    // youtu.be/<id>
    if (host.endsWith(QStringLiteral("youtu.be"))) {
        const QString id = u.path().mid(1).split(QLatin1Char('/')).value(0);
        return id.isEmpty() ? QString() : id;
    }

    // /watch?v=<id>
    const QString v = QUrlQuery(u).queryItemValue(QStringLiteral("v"));
    if (!v.isEmpty())
        return v;

    // /shorts/<id>, /embed/<id>, /live/<id>, /v/<id>
    const QStringList parts = u.path().split(QLatin1Char('/'), Qt::SkipEmptyParts);
    if (parts.size() >= 2) {
        const QString first = parts.at(0);
        if (first == QLatin1String("shorts") || first == QLatin1String("embed")
            || first == QLatin1String("live") || first == QLatin1String("v")) {
            return parts.at(1);
        }
    }
    return QString();
}

bool YouTubeEngine::isYouTubeUrl(const QString &url) const
{
    return !extractVideoId(url).isEmpty();
}

void YouTubeEngine::resolve(const QString &url)
{
    const QString videoId = extractVideoId(url);
    if (videoId.isEmpty()) {
        emit failed(QString(), tr("Not a YouTube link"));
        return;
    }
    m_pendingVideoId = videoId;
    m_attempt = 0;
    m_lastError.clear();
    fetchPlayer(videoId, defaultContexts().first(), 0);
}

void YouTubeEngine::tryNextContext(const QString &videoId, int attempt)
{
    const QList<ClientContext> contexts = defaultContexts();
    if (attempt >= contexts.size()) {
        emit failed(videoId, m_lastError.isEmpty() ? tr("No playable streams") : m_lastError);
        return;
    }
    fetchPlayer(videoId, contexts.at(attempt), attempt);
}

void YouTubeEngine::fetchPlayer(const QString &videoId, const ClientContext &ctx, int attempt)
{
    QJsonObject client;
    client.insert(QStringLiteral("clientName"), ctx.name);
    client.insert(QStringLiteral("clientVersion"), ctx.version);
    client.insert(QStringLiteral("hl"), QStringLiteral("en"));
    if (!ctx.androidSdk.isEmpty())
        client.insert(QStringLiteral("androidSdkVersion"), ctx.androidSdk);
    if (!ctx.deviceModel.isEmpty())
        client.insert(QStringLiteral("deviceModel"), ctx.deviceModel);
    if (!ctx.clientScreen.isEmpty())
        client.insert(QStringLiteral("clientScreen"), ctx.clientScreen);

    QJsonObject context;
    context.insert(QStringLiteral("client"), client);

    QJsonObject body;
    body.insert(QStringLiteral("context"), context);
    body.insert(QStringLiteral("videoId"), videoId);

    const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
    const QUrl endpoint(QStringLiteral("https://www.youtube.com/youtubei/v1/player?key=")
                        + ctx.apiKey + QStringLiteral("&prettyPrint=false"));

    QNetworkRequest request(endpoint);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("User-Agent",
                         "com.google.android.youtube/20.10.38 (Linux; U; Android 11) gzip");
    request.setRawHeader("X-YouTube-Client-Name", "3");
    request.setRawHeader("X-YouTube-Client-Version", "20.10.38");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);

    QNetworkReply *reply = m_nam->post(request, payload);
    connect(reply, &QNetworkReply::finished, this, &YouTubeEngine::onPlayerFinished);
    reply->setProperty("videoId", videoId);
    reply->setProperty("attempt", attempt);
}

void YouTubeEngine::onPlayerFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;

    const QString videoId = reply->property("videoId").toString();
    const int attempt = reply->property("attempt").toInt();

    if (reply->error() != QNetworkReply::NoError) {
        m_lastError = reply->errorString();
        reply->deleteLater();
        tryNextContext(videoId, attempt + 1);
        return;
    }

    const QByteArray data = reply->readAll();
    reply->deleteLater();

    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        m_lastError = tr("Invalid player response");
        tryNextContext(videoId, attempt + 1);
        return;
    }

    const QJsonObject player = doc.object();

    const QJsonObject status = player.value(QStringLiteral("playabilityStatus")).toObject();
    const QString statusText = status.value(QStringLiteral("status")).toString();
    if (statusText != QLatin1String("OK")) {
        m_lastError = status.value(QStringLiteral("reason")).toString();
        if (m_lastError.isEmpty())
            m_lastError = tr("Playability: %1").arg(statusText);
        tryNextContext(videoId, attempt + 1);
        return;
    }

    const QJsonObject streaming = player.value(QStringLiteral("streamingData")).toObject();
    const QJsonArray formats = streaming.value(QStringLiteral("formats")).toArray();
    const QJsonArray adaptive = streaming.value(QStringLiteral("adaptiveFormats")).toArray();

    // Prefer a progressive (muxed) format with a direct URL. The ANDROID client
    // currently returns plain URLs (no signatureCipher).
    static const QList<int> kProgressivePreference = { 22, 37, 18, 59, 78 };
    QJsonObject chosen;
    for (int itag : kProgressivePreference) {
        for (const QJsonValue &v : formats) {
            const QJsonObject f = v.toObject();
            if (f.value(QStringLiteral("itag")).toInt() == itag
                && f.contains(QStringLiteral("url"))) {
                chosen = f;
                break;
            }
        }
        if (!chosen.isEmpty()) break;
    }
    // Fallback: any progressive format with a URL.
    if (chosen.isEmpty()) {
        for (const QJsonValue &v : formats) {
            const QJsonObject f = v.toObject();
            if (f.contains(QStringLiteral("url"))) { chosen = f; break; }
        }
    }
    // Adaptive fallback: best video-only + best audio-only, merged by ffmpeg.
    if (chosen.isEmpty()) {
        QJsonObject bestVideo, bestAudio;
        int bestVideoPixels = -1;
        int bestAudioBitrate = -1;
        for (const QJsonValue &v : adaptive) {
            const QJsonObject f = v.toObject();
            if (!f.contains(QStringLiteral("url")))
                continue;
            const QString mime = f.value(QStringLiteral("mimeType")).toString();
            if (mime.contains(QStringLiteral("video"))) {
                const int w = f.value(QStringLiteral("width")).toInt();
                const int h = f.value(QStringLiteral("height")).toInt();
                if (w * h > bestVideoPixels) { bestVideoPixels = w * h; bestVideo = f; }
            } else if (mime.contains(QStringLiteral("audio"))) {
                const int br = f.value(QStringLiteral("bitrate")).toInt();
                if (br > bestAudioBitrate) { bestAudioBitrate = br; bestAudio = f; }
            }
        }

        if (!bestVideo.isEmpty() && !bestAudio.isEmpty()) {
            const QJsonObject details = player.value(QStringLiteral("videoDetails")).toObject();
            const QString title = details.value(QStringLiteral("title")).toString();
            const QString author = details.value(QStringLiteral("author")).toString();
            const qint64 duration = details.value(QStringLiteral("lengthSeconds")).toString().toLongLong();
            QString thumbnail;
            const QJsonArray thumbs = details.value(QStringLiteral("thumbnail")).toObject()
                                          .value(QStringLiteral("thumbnails")).toArray();
            if (!thumbs.isEmpty())
                thumbnail = thumbs.last().toObject().value(QStringLiteral("url")).toString();

            const QString quality = bestVideo.value(QStringLiteral("qualityLabel")).toString();
            const QString vMime = bestVideo.value(QStringLiteral("mimeType")).toString();
            const QString container = vMime.contains(QStringLiteral("webm")) ? QStringLiteral("webm")
                                    : QStringLiteral("mp4");
            emit resolvedAdaptive(videoId, title, author, duration, thumbnail,
                                  bestVideo.value(QStringLiteral("url")).toString(),
                                  bestAudio.value(QStringLiteral("url")).toString(),
                                  quality, container, defaultCaptionUrl(player));
            return;
        }

        emit failed(videoId, tr("No complete stream"));
        return;
    }

    const QUrl directUrl(chosen.value(QStringLiteral("url")).toString());
    const QString mime = chosen.value(QStringLiteral("mimeType")).toString();
    const QString quality = chosen.value(QStringLiteral("qualityLabel")).toString();
    const QString container = mime.contains(QStringLiteral("mp4")) ? QStringLiteral("mp4")
                        : mime.contains(QStringLiteral("webm")) ? QStringLiteral("webm")
                        : QStringLiteral("mp4");

    emitResolved(videoId, player, directUrl, mime, quality, container);
}

void YouTubeEngine::emitResolved(const QString &videoId, const QJsonObject &player,
                                 const QUrl &directUrl, const QString &mime,
                                 const QString &quality, const QString &container)
{
    const QJsonObject details = player.value(QStringLiteral("videoDetails")).toObject();
    const QString title = details.value(QStringLiteral("title")).toString();
    const QString author = details.value(QStringLiteral("author")).toString();
    const qint64 duration = details.value(QStringLiteral("lengthSeconds")).toString().toLongLong();

    QString thumbnail;
    const QJsonArray thumbs = details.value(QStringLiteral("thumbnail")).toObject()
                                  .value(QStringLiteral("thumbnails")).toArray();
    if (!thumbs.isEmpty())
        thumbnail = thumbs.last().toObject().value(QStringLiteral("url")).toString();

    emit resolved(videoId, title, author, duration, thumbnail,
                  directUrl.toString(), mime, quality, container, defaultCaptionUrl(player));
}

QString YouTubeEngine::defaultCaptionUrl(const QJsonObject &player)
{
    const QJsonArray tracks = player.value(QStringLiteral("captions")).toObject()
                                  .value(QStringLiteral("playerCaptionsTracklistRenderer")).toObject()
                                  .value(QStringLiteral("captionTracks")).toArray();
    for (const QJsonValue &v : tracks) {
        const QJsonObject t = v.toObject();
        const QString lang = t.value(QStringLiteral("languageCode")).toString();
        if (lang.startsWith(QLatin1String("en")))
            return t.value(QStringLiteral("baseUrl")).toString();
    }
    if (!tracks.isEmpty())
        return tracks.first().toObject().value(QStringLiteral("baseUrl")).toString();
    return QString();
}

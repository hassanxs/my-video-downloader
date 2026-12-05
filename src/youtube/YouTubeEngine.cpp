#include "YouTubeEngine.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonArray>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>

YouTubeEngine::YouTubeEngine(QNetworkAccessManager *nam, QObject *parent)
    : QObject(parent)
    , m_nam(nam)
{
}

QList<YouTubeEngine::ClientContext> YouTubeEngine::defaultContexts()
{
    return {
        // iOS usually exposes the highest resolutions with plain URLs.
        { QStringLiteral("IOS"), QStringLiteral("20.10.4"),
          QStringLiteral("AIzaSyB-63vPrdThhKuerbB2N_l70fzfj_9tL1Q"),
          QString(), QStringLiteral("iPhone14,3"), QString(),
          QStringLiteral("com.google.ios.youtube/20.10.4 (iPhone14,3; U; CPU iOS 17_4 like Mac OS X;) gzip"),
          QString() },
        // Android embed: wide compatibility, often 1440p/4K with plain URLs.
        { QStringLiteral("ANDROID"), QStringLiteral("20.10.38"),
          QStringLiteral("AIzaSyA8eiZmM1FaDVjRy-df2KTyQ_vz_yYM39w"),
          QStringLiteral("30"), QString(), QStringLiteral("EMBED"),
          QStringLiteral("com.google.android.youtube/20.10.38 (Linux; U; Android 11) gzip"),
          QStringLiteral("3") },
        // Plain Android as a fallback.
        { QStringLiteral("ANDROID"), QStringLiteral("20.10.38"),
          QStringLiteral("AIzaSyA8eiZmM1FaDVjRy-df2KTyQ_vz_yYM39w"),
          QStringLiteral("30"), QString(), QString(),
          QStringLiteral("com.google.android.youtube/20.10.38 (Linux; U; Android 11) gzip"),
          QStringLiteral("3") },
        // Mobile web.
        { QStringLiteral("MWEB"), QStringLiteral("2.20240101.01.00"),
          QStringLiteral("AIzaSyAO_FJ2SlqU8Q4STEHLGCilw_Y9_11qcW8"),
          QString(), QString(), QString(),
          QStringLiteral("Mozilla/5.0 (Linux; Android 11) AppleWebKit/537.36 Chrome/131 Mobile Safari/537.36"),
          QString() },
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
                           || host.endsWith(QStringLiteral("youtube-nocookie.com"))
                           || host.endsWith(QStringLiteral("music.youtube.com"));
    if (!isYoutube)
        return QString();

    if (host.endsWith(QStringLiteral("youtu.be"))) {
        const QString id = u.path().mid(1).split(QLatin1Char('/')).value(0);
        return id.isEmpty() ? QString() : id;
    }

    const QString v = QUrlQuery(u).queryItemValue(QStringLiteral("v"));
    if (!v.isEmpty())
        return v;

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
    m_pending = 0;
    m_total = 0;
    m_haveResult = false;
    m_best = Candidate();
    m_lastError.clear();

    const QList<ClientContext> contexts = defaultContexts();
    for (int i = 0; i < contexts.size(); ++i) {
        fetchPlayer(videoId, contexts.at(i), i);
        ++m_pending;
        ++m_total;
    }
}

void YouTubeEngine::fetchPlayer(const QString &videoId, const ClientContext &ctx, int index)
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
    body.insert(QStringLiteral("contentCheckOk"), true);
    body.insert(QStringLiteral("racyCheckOk"), true);

    const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
    const QUrl endpoint(QStringLiteral("https://www.youtube.com/youtubei/v1/player?key=")
                        + ctx.apiKey + QStringLiteral("&prettyPrint=false"));

    QNetworkRequest request(endpoint);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QString ua = ctx.userAgent;
    if (ua.isEmpty())
        ua = QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                            "(KHTML, like Gecko) Chrome/131.0 Safari/537.36");
    request.setRawHeader("User-Agent", ua.toUtf8());
    if (!ctx.clientNameHeader.isEmpty())
        request.setRawHeader("X-YouTube-Client-Name", ctx.clientNameHeader.toUtf8());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);

    QNetworkReply *reply = m_nam->post(request, payload);
    connect(reply, &QNetworkReply::finished, this, &YouTubeEngine::onPlayerFinished);
    reply->setProperty("videoId", videoId);
    reply->setProperty("index", index);
}

void YouTubeEngine::onPlayerFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    const QString videoId = reply->property("videoId").toString();
    const int index = reply->property("index").toInt();
    const QString error = reply->error() == QNetworkReply::NoError
                          ? QString() : reply->errorString();
    const QByteArray data = reply->readAll();
    reply->deleteLater();
    handlePlayerResponse(videoId, index, data, error);
}

void YouTubeEngine::handlePlayerResponse(const QString &videoId, int index,
                                         const QByteArray &data, const QString &networkError)
{
    Q_UNUSED(index)

    if (videoId != m_pendingVideoId || m_pending <= 0)
        return; // stale response

    if (!networkError.isEmpty()) {
        m_lastError = networkError;
        --m_pending;
        if (m_pending == 0)
            finishResolution(videoId);
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        m_lastError = tr("Invalid player response");
        --m_pending;
        if (m_pending == 0)
            finishResolution(videoId);
        return;
    }

    const QJsonObject player = doc.object();
    const QJsonObject status = player.value(QStringLiteral("playabilityStatus")).toObject();
    const QString statusText = status.value(QStringLiteral("status")).toString();
    if (statusText != QLatin1String("OK")) {
        m_lastError = status.value(QStringLiteral("reason")).toString();
        if (m_lastError.isEmpty())
            m_lastError = tr("Playability: %1").arg(statusText);
        --m_pending;
        if (m_pending == 0)
            finishResolution(videoId);
        return;
    }

    const Candidate candidate = bestCandidateForPlayer(player);
    if (candidate.pixels <= 0 || (candidate.videoUrl.isEmpty() && candidate.audioUrl.isEmpty())) {
        m_lastError = tr("No complete stream");
        --m_pending;
        if (m_pending == 0)
            finishResolution(videoId);
        return;
    }

    if (!m_haveResult || candidate.pixels > m_best.pixels
        || (candidate.pixels == m_best.pixels && candidate.muxed && !m_best.muxed)) {
        m_best = candidate;
        m_haveResult = true;
    }

    --m_pending;
    if (m_pending == 0)
        finishResolution(videoId);
}

YouTubeEngine::Candidate YouTubeEngine::bestCandidateForPlayer(const QJsonObject &player) const
{
    Candidate out;

    const QJsonObject details = player.value(QStringLiteral("videoDetails")).toObject();
    out.title = details.value(QStringLiteral("title")).toString();
    out.author = details.value(QStringLiteral("author")).toString();
    out.durationSeconds = details.value(QStringLiteral("lengthSeconds")).toString().toLongLong();
    const QJsonArray thumbs = details.value(QStringLiteral("thumbnail")).toObject()
                                  .value(QStringLiteral("thumbnails")).toArray();
    if (!thumbs.isEmpty())
        out.thumbnail = thumbs.last().toObject().value(QStringLiteral("url")).toString();
    out.captionUrl = defaultCaptionUrl(player);

    const QJsonObject streaming = player.value(QStringLiteral("streamingData")).toObject();
    const QJsonArray formats = streaming.value(QStringLiteral("formats")).toArray();
    const QJsonArray adaptive = streaming.value(QStringLiteral("adaptiveFormats")).toArray();

    // --- Progressive (muxed) candidates -------------------------------------
    QJsonObject muxedBest;
    int muxedPixels = -1;
    for (const QJsonValue &v : formats) {
        const QJsonObject f = v.toObject();
        if (!f.contains(QStringLiteral("url")))
            continue;
        const int w = f.value(QStringLiteral("width")).toInt();
        const int h = f.value(QStringLiteral("height")).toInt();
        if (w * h > muxedPixels) {
            muxedPixels = w * h;
            muxedBest = f;
        }
    }

    // --- Adaptive video + audio ---------------------------------------------
    QJsonObject videoBest, audioBest;
    int videoPixels = -1;
    int audioBitrate = -1;
    for (const QJsonValue &v : adaptive) {
        const QJsonObject f = v.toObject();
        if (!f.contains(QStringLiteral("url")))
            continue;
        const QString mime = f.value(QStringLiteral("mimeType")).toString().toLower();
        if (mime.contains(QStringLiteral("video"))) {
            const int w = f.value(QStringLiteral("width")).toInt();
            const int h = f.value(QStringLiteral("height")).toInt();
            if (w * h > videoPixels) {
                videoPixels = w * h;
                videoBest = f;
            }
        } else if (mime.contains(QStringLiteral("audio"))) {
            const int br = f.value(QStringLiteral("bitrate")).toInt();
            if (br > audioBitrate) {
                audioBitrate = br;
                audioBest = f;
            }
        }
    }

    const QString pickMime = [&]() -> QString {
        if (videoPixels >= muxedPixels && !videoBest.isEmpty() && !audioBest.isEmpty())
            return videoBest.value(QStringLiteral("mimeType")).toString();
        if (!muxedBest.isEmpty())
            return muxedBest.value(QStringLiteral("mimeType")).toString();
        return videoBest.value(QStringLiteral("mimeType")).toString();
    }();

    out.muxed = (muxedPixels >= videoPixels || videoBest.isEmpty() || audioBest.isEmpty())
                && !muxedBest.isEmpty();
    out.mime = pickMime;
    if (out.muxed) {
        out.pixels = muxedPixels;
        out.videoUrl = muxedBest.value(QStringLiteral("url")).toString();
        out.qualityLabel = muxedBest.value(QStringLiteral("qualityLabel")).toString();
    } else {
        out.pixels = videoPixels;
        out.videoUrl = videoBest.value(QStringLiteral("url")).toString();
        out.audioUrl = audioBest.value(QStringLiteral("url")).toString();
        out.qualityLabel = videoBest.value(QStringLiteral("qualityLabel")).toString();
    }

    const QString mime = out.mime.toLower();
    out.container = mime.contains(QStringLiteral("webm")) ? QStringLiteral("webm")
                                                           : QStringLiteral("mp4");
    if (out.container.isEmpty())
        out.container = QStringLiteral("mp4");
    return out;
}

void YouTubeEngine::finishResolution(const QString &videoId)
{
    if (m_haveResult) {
        const Candidate &c = m_best;
        if (c.muxed) {
            emit resolved(videoId, c.title, c.author, c.durationSeconds, c.thumbnail,
                          c.videoUrl, c.mime, c.qualityLabel, c.container, c.captionUrl);
        } else {
            emit resolvedAdaptive(videoId, c.title, c.author, c.durationSeconds, c.thumbnail,
                                  c.videoUrl, c.audioUrl, c.qualityLabel, c.container,
                                  c.captionUrl);
        }
        return;
    }
    emit failed(videoId, m_lastError.isEmpty() ? tr("No playable streams") : m_lastError);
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
    return QString();
}

QString YouTubeEngine::commonString(const QJsonObject &player, const char *key)
{
    return player.value(QString::fromLatin1(key)).toString();
}

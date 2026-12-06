#include "YouTubeEngine.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>
#include <QUrlQuery>

YouTubeEngine::YouTubeEngine(QNetworkAccessManager *nam, QObject *parent)
    : QObject(parent)
    , m_nam(nam)
{
}

QList<YouTubeEngine::ClientContext> YouTubeEngine::defaultContexts()
{
    QList<ClientContext> list;
    // visionOS: currently the most reliable high-resolution client.
    list.append(ClientContext{
        QStringLiteral("VISIONOS"), QStringLiteral("1.02"),
        QString(), QString(), QStringLiteral("Apple"),
        QStringLiteral("RealityDevice17,1"), QStringLiteral("visionOS"),
        QStringLiteral("26.5.23O471"), QString(),
        QStringLiteral("Mozilla/5.0 (Macintosh; Intel Mac OS X 15_7_3) AppleWebKit/605.1.15 "
                       "(KHTML, like Gecko) Version/26.0 Safari/605.1.15"),
        QStringLiteral("101"), false });
    // Samsung TV (vendor's first-choice client).
    list.append(ClientContext{
        QStringLiteral("TVHTML5"), QStringLiteral("5.20260707"),
        QString(), QString(), QStringLiteral("Samsung"),
        QStringLiteral("UKS9800"), QStringLiteral("Tizen"),
        QStringLiteral("2.4.0"), QString(),
        QStringLiteral("Mozilla/5.0 (SMART-TV; Linux; Tizen 2.4.0) AppleWebKit/538.1 "
                       "(KHTML, like Gecko) Version/2.4.0 TV Safari/538.1"),
        QStringLiteral("7"), false });
    // Mobile web.
    list.append(ClientContext{
        QStringLiteral("MWEB"), QStringLiteral("2.20240101.01.00"),
        QString(), QString(), QString(), QString(), QString(), QString(), QString(),
        QStringLiteral("Mozilla/5.0 (Linux; Android 11) AppleWebKit/537.36 "
                       "(KHTML, like Gecko) Chrome/131 Mobile Safari/537.36"),
        QString(), false });
    // Embedded web player.
    list.append(ClientContext{
        QStringLiteral("WEB_EMBEDDED_PLAYER"), QStringLiteral("1.20240101.01.00"),
        QString(), QString(), QString(), QString(), QString(), QString(), QString(),
        QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                       "(KHTML, like Gecko) Chrome/131 Safari/537.36"),
        QStringLiteral("56"), true });
    // Android (embed screen) — fallback; often SABR-only now.
    list.append(ClientContext{
        QStringLiteral("ANDROID"), QStringLiteral("20.10.38"),
        QStringLiteral("AIzaSyA8eiZmM1FaDVjRy-df2KTyQ_vz_yYM39w"),
        QStringLiteral("30"), QString(), QString(), QString(), QString(),
        QStringLiteral("EMBED"),
        QStringLiteral("com.google.android.youtube/20.10.38 (Linux; U; Android 11) gzip"),
        QStringLiteral("3"), false });
    // iOS fallback.
    list.append(ClientContext{
        QStringLiteral("IOS"), QStringLiteral("20.10.4"),
        QStringLiteral("AIzaSyB-63vPrdThhKuerbB2N_l70fzfj_9tL1Q"),
        QString(), QString(), QStringLiteral("iPhone14,3"), QString(), QString(), QString(),
        QStringLiteral("com.google.ios.youtube/20.10.4 (iPhone14,3; U; CPU iOS 17_4 like Mac OS X;) gzip"),
        QString(), false });
    return list;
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
    m_haveResult = false;
    m_best = Candidate();
    m_lastError.clear();
    m_signatureTimestamp = 0;
    m_visitorData.clear();

    // The watch page supplies the signature timestamp and visitor id that
    // TV/visionOS clients expect; failure here still lets the old path run.
    fetchWatchPage(videoId);
}

void YouTubeEngine::fetchWatchPage(const QString &videoId)
{
    const QUrl pageUrl(QStringLiteral("https://www.youtube.com/watch?v=") + videoId);
    QNetworkRequest request(pageUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                                     "AppleWebKit/537.36 (KHTML, like Gecko) "
                                     "Chrome/131.0 Safari/537.36"));
    request.setRawHeader("Accept-Language", "en-US,en;q=0.9");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(20000);

    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &YouTubeEngine::onWatchPageFinished);
    reply->setProperty("videoId", videoId);
}

void YouTubeEngine::onWatchPageFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    const QString videoId = reply->property("videoId").toString();
    const QByteArray data = reply->readAll();
    reply->deleteLater();

    if (videoId != m_pendingVideoId)
        return;

    const QString html = QString::fromUtf8(data);
    static const QRegularExpression stsRe(QStringLiteral("\"signatureTimestamp\"\\s*:\\s*(\\d+)"));
    static const QRegularExpression visitorRe(QStringLiteral("\"visitorData\"\\s*:\\s*\"([^\"]+)\""));
    const auto sts = stsRe.match(html);
    if (sts.hasMatch())
        m_signatureTimestamp = sts.captured(1).toLongLong();
    const auto visitor = visitorRe.match(html);
    if (visitor.hasMatch())
        m_visitorData = visitor.captured(1);

    startClientQueries(videoId);
}

void YouTubeEngine::startClientQueries(const QString &videoId)
{
    const QList<ClientContext> contexts = defaultContexts();
    m_pending = 0;
    for (int i = 0; i < contexts.size(); ++i) {
        fetchPlayer(videoId, contexts.at(i), i);
        ++m_pending;
    }
}

void YouTubeEngine::fetchPlayer(const QString &videoId, const ClientContext &ctx, int index)
{
    QJsonObject client;
    client.insert(QStringLiteral("clientName"), ctx.name);
    client.insert(QStringLiteral("clientVersion"), ctx.version);
    client.insert(QStringLiteral("hl"), QStringLiteral("en"));
    client.insert(QStringLiteral("gl"), QStringLiteral("US"));
    if (!ctx.androidSdk.isEmpty())
        client.insert(QStringLiteral("androidSdkVersion"), ctx.androidSdk);
    if (!ctx.deviceMake.isEmpty())
        client.insert(QStringLiteral("deviceMake"), ctx.deviceMake);
    if (!ctx.deviceModel.isEmpty())
        client.insert(QStringLiteral("deviceModel"), ctx.deviceModel);
    if (!ctx.osName.isEmpty())
        client.insert(QStringLiteral("osName"), ctx.osName);
    if (!ctx.osVersion.isEmpty())
        client.insert(QStringLiteral("osVersion"), ctx.osVersion);
    if (!ctx.clientScreen.isEmpty())
        client.insert(QStringLiteral("clientScreen"), ctx.clientScreen);

    QJsonObject context;
    context.insert(QStringLiteral("client"), client);
    if (ctx.embedded)
        context.insert(QStringLiteral("thirdParty"),
                       QJsonObject{ { QStringLiteral("embedUrl"),
                                      QStringLiteral("https://www.youtube.com") } });

    QJsonObject body;
    body.insert(QStringLiteral("context"), context);
    body.insert(QStringLiteral("videoId"), videoId);
    body.insert(QStringLiteral("contentCheckOk"), true);
    body.insert(QStringLiteral("racyCheckOk"), true);
    if (m_signatureTimestamp > 0) {
        QJsonObject contentPlayback;
        contentPlayback.insert(QStringLiteral("html5Preference"),
                               QStringLiteral("HTML5_PREF_WANTS"));
        contentPlayback.insert(QStringLiteral("signatureTimestamp"), m_signatureTimestamp);
        body.insert(QStringLiteral("playbackContext"),
                    QJsonObject{ { QStringLiteral("contentPlaybackContext"), contentPlayback } });
    }

    const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
    QString endpoint = QStringLiteral("https://www.youtube.com/youtubei/v1/player");
    const QString key = ctx.apiKey.isEmpty()
                            ? QStringLiteral("AIzaSyAO_FJ2SlqU8Q4STEHLGCilw_Y9_11qcW8")
                            : ctx.apiKey;
    endpoint += QStringLiteral("?key=") + key + QStringLiteral("&prettyPrint=false");

    QNetworkRequest request(endpoint);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QString ua = ctx.userAgent;
    if (ua.isEmpty())
        ua = QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                            "(KHTML, like Gecko) Chrome/131.0 Safari/537.36");
    request.setRawHeader("User-Agent", ua.toUtf8());
    if (!ctx.clientNameHeader.isEmpty())
        request.setRawHeader("X-YouTube-Client-Name", ctx.clientNameHeader.toUtf8());
    request.setRawHeader("X-YouTube-Client-Version", ctx.version.toUtf8());
    request.setRawHeader("Origin", "https://www.youtube.com");
    request.setRawHeader("Referer", "https://www.youtube.com/");
    if (!m_visitorData.isEmpty())
        request.setRawHeader("X-Goog-Visitor-Id", m_visitorData.toUtf8());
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
        return;

    auto fail = [&]() {
        --m_pending;
        if (m_pending == 0)
            finishResolution(videoId);
    };

    if (!networkError.isEmpty()) {
        m_lastError = networkError;
        fail();
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        m_lastError = tr("Invalid player response");
        fail();
        return;
    }

    const QJsonObject player = doc.object();
    const QJsonObject status = player.value(QStringLiteral("playabilityStatus")).toObject();
    const QString statusText = status.value(QStringLiteral("status")).toString();
    if (statusText != QLatin1String("OK")) {
        m_lastError = status.value(QStringLiteral("reason")).toString();
        if (m_lastError.isEmpty())
            m_lastError = tr("Playability: %1").arg(statusText);
        fail();
        return;
    }

    const Candidate candidate = bestCandidateForPlayer(player);
    if (candidate.pixels <= 0 || (candidate.videoUrl.isEmpty() && candidate.audioUrl.isEmpty())) {
        m_lastError = tr("No complete stream");
        fail();
        return;
    }

    if (!m_haveResult || candidate.pixels > m_best.pixels
        || (candidate.pixels == m_best.pixels && candidate.muxed && !m_best.muxed)) {
        m_best = candidate;
        m_haveResult = true;
    }
    fail();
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

    QJsonObject muxedBest;
    int muxedPixels = -1;
    for (const QJsonValue &v : formats) {
        const QJsonObject f = v.toObject();
        if (!f.contains(QStringLiteral("url")))
            continue;
        const int w = f.value(QStringLiteral("width")).toInt();
        const int h = f.value(QStringLiteral("height")).toInt();
        if (w * h > muxedPixels) { muxedPixels = w * h; muxedBest = f; }
    }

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
            if (w * h > videoPixels) { videoPixels = w * h; videoBest = f; }
        } else if (mime.contains(QStringLiteral("audio"))) {
            const int br = f.value(QStringLiteral("bitrate")).toInt();
            if (br > audioBitrate) { audioBitrate = br; audioBest = f; }
        }
    }

    const bool preferAdaptive = videoPixels > muxedPixels && !videoBest.isEmpty() && !audioBest.isEmpty();
    out.muxed = !preferAdaptive && !muxedBest.isEmpty();
    if (!out.muxed && videoBest.isEmpty() && !muxedBest.isEmpty())
        out.muxed = true;

    if (out.muxed) {
        out.pixels = muxedPixels;
        out.videoUrl = muxedBest.value(QStringLiteral("url")).toString();
        out.mime = muxedBest.value(QStringLiteral("mimeType")).toString();
        out.qualityLabel = muxedBest.value(QStringLiteral("qualityLabel")).toString();
    } else {
        out.pixels = videoPixels;
        out.videoUrl = videoBest.value(QStringLiteral("url")).toString();
        out.audioUrl = audioBest.value(QStringLiteral("url")).toString();
        out.mime = videoBest.value(QStringLiteral("mimeType")).toString();
        out.qualityLabel = videoBest.value(QStringLiteral("qualityLabel")).toString();
    }

    const QString mime = out.mime.toLower();
    out.container = mime.contains(QStringLiteral("webm")) ? QStringLiteral("webm")
                                                           : QStringLiteral("mp4");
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

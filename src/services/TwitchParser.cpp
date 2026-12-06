#include "TwitchParser.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <QUrlQuery>

namespace {
const char *kClientId = "ue6666qo983tsx6so1t0vnawi233wa";
}

TwitchParser::TwitchParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

bool TwitchParser::canHandle(const QUrl &url) const
{
    return url.host() == QLatin1String("twitch.tv")
           || url.host().endsWith(QLatin1String(".twitch.tv"));
}

void TwitchParser::resolve(const QUrl &url)
{
    m_source = url;
    const QStringList parts = url.path().split(QLatin1Char('/'), Qt::SkipEmptyParts);

    // /videos/<id> (also /<channel>/video/<id>)
    static const QRegularExpression videosRe(QStringLiteral("/videos/(\\d+)"));
    const auto vm = videosRe.match(url.toString());
    if (vm.hasMatch()) {
        m_isVod = true;
        m_videoId = vm.captured(1);
        fetchToken(true, m_videoId);
        return;
    }

    // Otherwise treat the first path segment as a live channel login.
    if (!parts.isEmpty()) {
        m_isVod = false;
        m_videoId = parts.first();
        fetchToken(false, m_videoId);
        return;
    }

    emit failed(serviceId(), url, tr("Not a Twitch video or channel link"));
}

void TwitchParser::fetchToken(bool isVod, const QString &id)
{
    const QString operation = isVod ? QStringLiteral("VideoPlaybackAccessToken")
                                    : QStringLiteral("StreamPlaybackAccessToken");
    const QString paramName = isVod ? QStringLiteral("videoID") : QStringLiteral("channelLogin");

    QJsonObject body;
    body.insert(QStringLiteral("query"),
                QStringLiteral("{ %1(%2: \"%3\", params: { platform: \"web\", "
                               "playerBackend: \"mediaplayer\", playerType: \"site\" }) "
                               "{ value signature } }").arg(operation, paramName, id));

    const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
    QNetworkRequest request(QUrl(QStringLiteral("https://gql.twitch.tv/gql")));
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("text/plain;charset=UTF-8"));
    request.setRawHeader("Client-ID", kClientId);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                                     "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0 Safari/537.36"));
    request.setTransferTimeout(25000);

    QNetworkReply *reply = m_nam->post(request, payload);
    reply->setProperty("isVod", isVod);
    reply->setProperty("videoId", id);
    connect(reply, &QNetworkReply::finished, this, &TwitchParser::onFinished);
}

void TwitchParser::onFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    const bool isVod = reply->property("isVod").toBool();
    const QString id = reply->property("videoId").toString();
    const QUrl source = m_source;

    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), source, err);
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();

    const QJsonObject data = doc.object().value(QStringLiteral("data")).toObject();
    QJsonObject token;
    if (isVod)
        token = data.value(QStringLiteral("VideoPlaybackAccessToken")).toObject();
    else
        token = data.value(QStringLiteral("StreamPlaybackAccessToken")).toObject();

    const QString value = token.value(QStringLiteral("value")).toString();
    const QString signature = token.value(QStringLiteral("signature")).toString();
    if (value.isEmpty() || signature.isEmpty()) {
        emit failed(serviceId(), source, tr("Twitch playback token unavailable"));
        return;
    }

    QString playlist;
    if (isVod)
        playlist = QStringLiteral("https://usher.ttvnw.net/vod/") + id + QStringLiteral(".m3u8?");
    else
        playlist = QStringLiteral("https://usher.ttvnw.net/api/channel/hls/") + id
                   + QStringLiteral(".m3u8?");

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("allow_source"), QStringLiteral("true"));
    query.addQueryItem(QStringLiteral("allow_audio_only"), QStringLiteral("true"));
    query.addQueryItem(QStringLiteral("allow_spectre"), QStringLiteral("true"));
    query.addQueryItem(QStringLiteral("platform"), QStringLiteral("web"));
    query.addQueryItem(QStringLiteral("player"), QStringLiteral("twitchweb"));
    query.addQueryItem(QStringLiteral("supported_codecs"), QStringLiteral("av1,h265,h264"));
    query.addQueryItem(QStringLiteral("playlist_include_framerate"), QStringLiteral("true"));
    query.addQueryItem(QStringLiteral("p"),
                       QString::number(QRandomGenerator::global()->bounded(9000000) + 1000000));
    query.addQueryItem(QStringLiteral("token"), value);
    query.addQueryItem(QStringLiteral("sig"), signature);
    playlist += query.toString(QUrl::FullyEncoded);

    emit resolved(serviceId(), source, QString(), QString(), QString(), playlist,
                  QStringLiteral("application/x-mpegURL"), QString(), QStringLiteral("m3u8"));
}

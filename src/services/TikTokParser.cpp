#include "TikTokParser.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

TikTokParser::TikTokParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

QString TikTokParser::extractVideoId(const QUrl &url)
{
    const QRegularExpression re(QStringLiteral("/video/(\\d+)"));
    const auto m = re.match(url.toString());
    return m.hasMatch() ? m.captured(1) : QString();
}

bool TikTokParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    return host == QLatin1String("tiktok.com") || host.endsWith(QLatin1String(".tiktok.com"));
}

void TikTokParser::resolve(const QUrl &url)
{
    m_source = url;
    m_videoId = extractVideoId(url);
    if (m_videoId.isEmpty()) {
        emit failed(serviceId(), url, tr("TikTok: cannot find video id"));
        return;
    }

    const QString endpoint = QStringLiteral("https://www.tiktok.com/oembed?url=")
                             + QString::fromUtf8(QUrl::toPercentEncoding(url.toString()));
    auto request = QNetworkRequest{QUrl(endpoint)};
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                                      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36");
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &TikTokParser::onOEmbedFinished);
}

void TikTokParser::onOEmbedFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;

    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), m_source, err);
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();
    const QJsonObject o = doc.object();
    m_title = o.value(QStringLiteral("title")).toString();
    m_author = o.value(QStringLiteral("author_name")).toString();
    m_thumbnail = o.value(QStringLiteral("thumbnail_url")).toString();

    // Best-effort: TikTok's public play endpoint.
    const QUrl playUrl(QStringLiteral("https://api.tiktok.com/aweme/v1/play/?aweme_id=") + m_videoId);
    auto request = QNetworkRequest{playUrl};
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                                      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36");
    request.setTransferTimeout(20000);
    QNetworkReply *play = m_nam->get(request);
    connect(play, &QNetworkReply::finished, this, &TikTokParser::onPlayFinished);
}

void TikTokParser::onPlayFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;

    const QVariant redirect = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
    const QString location = redirect.toUrl().toString();
    if (!location.isEmpty() && location != m_source.toString()) {
        reply->deleteLater();
        emit resolved(serviceId(), m_source, m_title, m_author, m_thumbnail, location,
                      QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
        return;
    }

    const QString err = reply->error() == QNetworkReply::NoError
        ? tr("TikTok: no direct stream (signed API required)") : reply->errorString();
    reply->deleteLater();
    emit failed(serviceId(), m_source, err);
}

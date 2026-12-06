#include "TikTokParser.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QList>

namespace {
const char *kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";
}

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

    const QUrl endpoint(QStringLiteral("https://www.tiktok.com/oembed?url=")
                        + QString::fromUtf8(QUrl::toPercentEncoding(url.toString())));
    QNetworkRequest request(endpoint);
    request.setRawHeader("User-Agent", kUserAgent);
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &TikTokParser::onOEmbedFinished);
}

void TikTokParser::onOEmbedFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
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

    fetchPage();
}

void TikTokParser::fetchPage()
{
    QNetworkRequest request(m_source);
    request.setRawHeader("User-Agent", kUserAgent);
    request.setRawHeader("Accept-Language", "en-US,en;q=0.9");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &TikTokParser::onPageFinished);
}

void TikTokParser::onPageFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;

    if (reply->error() != QNetworkReply::NoError) {
        reply->deleteLater();
        fetchResolver();
        return;
    }

    const QString html = QString::fromUtf8(reply->readAll());
    reply->deleteLater();

    static const QList<QRegularExpression> patterns = {
        QRegularExpression(QStringLiteral("\"playAddr\"\\s*:\\s*\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("\"downloadAddr\"\\s*:\\s*\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("\"playApi\"\\s*:\\s*\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("\"contentUrl\"\\s*:\\s*\"([^\"]+\\.(?:mp4|m3u8)[^\"]*)\"")),
    };
    for (const QRegularExpression &re : patterns) {
        const auto m = re.match(html);
        if (m.hasMatch()) {
            QString direct = m.captured(1);
            direct.replace(QLatin1String("\\/"), QLatin1String("/"));
            emit resolved(serviceId(), m_source, m_title, m_author, m_thumbnail, direct,
                          QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
            return;
        }
    }

    fetchResolver();
}

void TikTokParser::fetchResolver()
{
    const QUrl endpoint(QStringLiteral("https://www.tikwm.com/api/?url=")
                        + QString::fromUtf8(QUrl::toPercentEncoding(m_source.toString())));
    QNetworkRequest request(endpoint);
    request.setRawHeader("User-Agent", kUserAgent);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &TikTokParser::onResolverFinished);
}

void TikTokParser::onResolverFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;

    const QUrl source = m_source;
    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), source, err);
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("code")).toInt() != 0) {
        emit failed(serviceId(), source,
                    root.value(QStringLiteral("msg")).toString(
                        QStringLiteral("TikTok resolver unavailable")));
        return;
    }

    const QJsonObject data = root.value(QStringLiteral("data")).toObject();
    QString direct = data.value(QStringLiteral("hdplay")).toString();
    if (direct.isEmpty())
        direct = data.value(QStringLiteral("play")).toString();
    if (direct.isEmpty()) {
        emit failed(serviceId(), source, tr("TikTok: no direct stream"));
        return;
    }
    if (direct.startsWith(QLatin1String("//")))
        direct.prepend(QStringLiteral("https:"));

    const QString title = data.value(QStringLiteral("title")).toString(m_title);
    const QString author = data.value(QStringLiteral("author")).toString(m_author);
    const QString thumb = data.value(QStringLiteral("cover")).toString(m_thumbnail);

    emit resolved(serviceId(), source, title, author, thumb, direct,
                  QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
}

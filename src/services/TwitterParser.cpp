#include "TwitterParser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>

namespace {
const char *kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/131.0 Safari/537.36";
}

TwitterParser::TwitterParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

QString TwitterParser::extractTweetId(const QUrl &url)
{
    static const QRegularExpression re(QStringLiteral("/status(?:es)?/(\\d+)"));
    const auto m = re.match(url.toString());
    return m.hasMatch() ? m.captured(1) : QString();
}

bool TwitterParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    return host == QLatin1String("x.com") || host.endsWith(QLatin1String(".x.com"))
           || host == QLatin1String("twitter.com")
           || host.endsWith(QLatin1String(".twitter.com"))
           // Embed/proxy hosts that serve the same post.
           || host == QLatin1String("vxtwitter.com")
           || host == QLatin1String("fxtwitter.com")
           || host == QLatin1String("fixupx.com")
           || host == QLatin1String("fixvx.com");
}

static QUrl canonicalPost(const QUrl &url)
{
    static const QRegularExpression re(QStringLiteral(
        "(?:x|twitter|vxtwitter|fxtwitter|fixupx|fixvx)\\.com/"
        "([A-Za-z0-9_]{1,15})/status/(\\d+)"));
    const auto m = re.match(url.toString());
    if (!m.hasMatch())
        return url;
    return QUrl(QStringLiteral("https://x.com/%1/status/%2")
                    .arg(m.captured(1), m.captured(2)));
}

void TwitterParser::resolve(const QUrl &url)
{
    m_source = canonicalPost(url);
    m_tweetId = extractTweetId(m_source);
    m_pageFallback = false;
    if (m_tweetId.isEmpty()) {
        emit failed(serviceId(), url, tr("Not an X post link"));
        return;
    }

    const QUrl endpoint(QStringLiteral("https://cdn.syndication.twimg.com/tweet-result?id=")
                        + m_tweetId + QStringLiteral("&token=a"));
    QNetworkRequest request(endpoint);
    request.setRawHeader("User-Agent", kUserAgent);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &TwitterParser::onFinished);
}

void TwitterParser::fetchPage()
{
    m_pageFallback = true;
    QNetworkRequest request(m_source);
    request.setRawHeader("User-Agent", kUserAgent);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &TwitterParser::onFinished);
}

void TwitterParser::emitFromVariants(const QString &title, const QString &author,
                                     const QString &thumb, const QVariantList &variants)
{
    QString best;
    int bestBitrate = -1;
    for (const QVariant &v : variants) {
        const QJsonObject o = v.toJsonObject();
        const QString type = o.value(QStringLiteral("content_type")).toString();
        if (!type.contains(QLatin1String("mp4")))
            continue;
        const int bitrate = o.value(QStringLiteral("bitrate")).toInt();
        const QString url = o.value(QStringLiteral("url")).toString();
        if (!url.isEmpty() && bitrate > bestBitrate) {
            bestBitrate = bitrate;
            best = url;
        }
    }
    if (best.isEmpty())
        return;

    // Prefer the post text (first line); fall back to author, then a generic label.
    QString niceTitle = title.split(QLatin1Char('\n')).first().trimmed();
    // Drop bare links so the title isn't just a t.co URL.
    niceTitle.remove(QRegularExpression(QStringLiteral("https?://\\S+")));
    niceTitle = niceTitle.trimmed();
    if (niceTitle.isEmpty())
        niceTitle = author;
    if (niceTitle.isEmpty())
        niceTitle = tr("X Video");
    if (niceTitle.size() > 80)
        niceTitle = niceTitle.left(77) + QLatin1String("...");

    emit resolved(serviceId(), m_source, niceTitle, author, thumb, best,
                  QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
}

void TwitterParser::onFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;

    const bool isFallback = m_pageFallback;
    const QUrl source = m_source;
    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        if (!isFallback) {
            fetchPage();
            return;
        }
        emit failed(serviceId(), source, err);
        return;
    }

    const QByteArray data = reply->readAll();
    reply->deleteLater();

    if (isFallback) {
        const QString html = QString::fromUtf8(data);
        static const QList<QRegularExpression> patterns = {
            QRegularExpression(QStringLiteral("\"media_url_https\"\\s*:\\s*\"([^\"]+)\"")),
            QRegularExpression(QStringLiteral("(https?://[^\"'\\\\ ]+\\.mp4[^\"'\\\\ ]*)"))
        };
        for (const QRegularExpression &re : patterns) {
            const auto m = re.match(html);
            if (m.hasMatch()) {
                QString direct = m.captured(1);
                direct.replace(QLatin1String("\\/"), QLatin1String("/"));
                emit resolved(serviceId(), source, QString(), QString(), QString(), direct,
                              QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
                return;
            }
        }
        emit failed(serviceId(), source, tr("X: no video found on the page"));
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        fetchPage();
        return;
    }
    const QJsonObject o = doc.object();
    const QString title = o.value(QStringLiteral("text")).toString();
    const QString author = o.value(QStringLiteral("author_name")).toString();
    QString thumb = o.value(QStringLiteral("media_url_https")).toString();

    // Newer payloads nest media under mediaDetails / video.
    QVariantList variants;
    const QJsonArray details = o.value(QStringLiteral("mediaDetails")).toArray();
    for (const QJsonValue &v : details) {
        const QJsonObject m = v.toObject();
        const QJsonObject info = m.value(QStringLiteral("video_info")).toObject();
        const QJsonArray vs = info.value(QStringLiteral("variants")).toArray();
        for (const QJsonValue &vv : vs)
            variants.append(vv.toObject());
        if (thumb.isEmpty())
            thumb = m.value(QStringLiteral("media_url_https")).toString();
    }
    if (variants.isEmpty()) {
        const QJsonObject video = o.value(QStringLiteral("video")).toObject();
        const QJsonArray vs = video.value(QStringLiteral("variants")).toArray();
        for (const QJsonValue &vv : vs)
            variants.append(vv.toObject());
    }

    if (!variants.isEmpty()) {
        emitFromVariants(title, author, thumb, variants);
        return;
    }

    // No video in the syndication payload: try the page once.
    fetchPage();
}

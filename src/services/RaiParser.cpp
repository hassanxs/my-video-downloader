#include "RaiParser.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>

namespace {
const char *kHeaders =
    "Referer: https://www.raiplay.it/\r\n"
    "Origin: https://www.raiplay.it\r\n"
    "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
    "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131 Safari/537.36\r\n";
}

RaiParser::RaiParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

bool RaiParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    return host == QLatin1String("raiplay.it") || host.endsWith(QLatin1String(".raiplay.it"))
           || host == QLatin1String("rai.it") || host.endsWith(QLatin1String(".rai.it"));
}

void RaiParser::resolve(const QUrl &url)
{
    m_source = url;
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                                     "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131 Safari/537.36"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &RaiParser::onFinished);
}

void RaiParser::onFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;

    // Follow the relinker once ourselves so the UI gets a direct stream URL.
    const QVariant redirect = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
    const QString location = redirect.toUrl().toString();
    if (!location.isEmpty()) {
        const QUrl source = m_source;
        reply->deleteLater();
        emit resolved(serviceId(), source, m_title, QString(), QString(), location,
                      QStringLiteral("application/x-mpegURL"), QString(),
                      QStringLiteral("m3u8"), QString::fromLatin1(kHeaders));
        return;
    }

    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), m_source, err);
        return;
    }

    const QString html = QString::fromUtf8(reply->readAll());
    reply->deleteLater();

    static const QRegularExpression titleRe(
        QStringLiteral("<meta\\s+property=\"og:title\"\\s+content=\"([^\"]+)\""));
    const auto tm = titleRe.match(html);
    if (tm.hasMatch())
        m_title = tm.captured(1);

    static const QList<QRegularExpression> patterns = {
        QRegularExpression(QStringLiteral("\"content_url\"\\s*:\\s*\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("\"mediapolis\"\\s*:\\s*\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("\"contentUrl\"\\s*:\\s*\"([^\"]+\\.(?:mp4|m3u8)[^\"]*)\""))
    };
    QString direct;
    for (const QRegularExpression &re : patterns) {
        const auto m = re.match(html);
        if (m.hasMatch()) { direct = m.captured(1); break; }
    }
    if (direct.contains(QLatin1String("\\/")))
        direct.replace(QLatin1String("\\/"), QLatin1String("/"));

    if (direct.isEmpty()) {
        emit failed(serviceId(), m_source, tr("No RaiPlay stream found on the page"));
        return;
    }

    // Ask the relinker for the final playlist/media URL via a HEAD-like GET.
    QNetworkRequest follow{QUrl(direct)};
    follow.setHeader(QNetworkRequest::UserAgentHeader,
                     QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                                    "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131 Safari/537.36"));
    follow.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                        QNetworkRequest::NoLessSafeRedirectPolicy);
    follow.setTransferTimeout(25000);
    QNetworkReply *second = m_nam->get(follow);
    connect(second, &QNetworkReply::finished, this, [this, second]() {
        second->deleteLater();
        const QVariant r = second->attribute(QNetworkRequest::RedirectionTargetAttribute);
        const QString loc = r.toUrl().toString();
        if (!loc.isEmpty()) {
            emit resolved(serviceId(), m_source, m_title, QString(), QString(), loc,
                          QStringLiteral("application/x-mpegURL"), QString(),
                          QStringLiteral("m3u8"), QString::fromLatin1(kHeaders));
        } else if (second->error() == QNetworkReply::NoError) {
            // Relinker returned the playlist body directly.
            emit resolved(serviceId(), m_source, m_title, QString(), QString(),
                          second->url().toString(),
                          QStringLiteral("application/x-mpegURL"), QString(),
                          QStringLiteral("m3u8"), QString::fromLatin1(kHeaders));
        } else {
            emit failed(serviceId(), m_source, second->errorString());
        }
    });
}

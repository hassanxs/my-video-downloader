#include "PageMediaParser.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QList>

namespace {
const char *kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/131.0 Safari/537.36";
}

PageMediaParser::PageMediaParser(const Config &config, QNetworkAccessManager *nam,
                                 QObject *parent)
    : ServiceParser(parent)
    , m_config(config)
    , m_nam(nam)
{
}

bool PageMediaParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    bool hostOk = false;
    for (const QString &h : m_config.hosts) {
        if (host == h || host.endsWith(QLatin1Char('.') + h)) { hostOk = true; break; }
    }
    if (!hostOk)
        return false;
    if (!m_config.pathFilter.isEmpty())
        return url.path().contains(m_config.pathFilter);
    return true;
}

void PageMediaParser::resolve(const QUrl &url)
{
    m_source = url;
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, kUserAgent);
    request.setRawHeader("Accept-Language", "en-US,en;q=0.9");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &PageMediaParser::onFinished);
}

void PageMediaParser::onFinished()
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

    const QString html = QString::fromUtf8(reply->readAll());
    reply->deleteLater();

    QString title;
    static const QRegularExpression titleRe(
        QStringLiteral("<meta\\s+property=\"og:title\"\\s+content=\"([^\"]+)\""));
    const auto tm = titleRe.match(html);
    if (tm.hasMatch())
        title = tm.captured(1).trimmed();

    static const QList<QRegularExpression> patterns = {
        QRegularExpression(QStringLiteral("<meta\\s+property=\"og:video\"\\s+content=\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("\"playAddr\"\\s*:\\s*\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("\"videoUrl\"\\s*:\\s*\"([^\"]+\\.(?:mp4|m3u8)[^\"]*)\"")),
        QRegularExpression(QStringLiteral("\"contentUrl\"\\s*:\\s*\"([^\"]+\\.(?:mp4|m3u8)[^\"]*)\"")),
        QRegularExpression(QStringLiteral("\"(?:download_url|downloadAddr|url)\"\\s*:\\s*\"([^\"]+\\.(?:mp4|m3u8)[^\"]*)\"")),
        QRegularExpression(QStringLiteral("(https?://[^\"'\\\\ ]+\\.mp4[^\"'\\\\ ]*)")),
        QRegularExpression(QStringLiteral("(https?://[^\"'\\\\ ]+\\.m3u8[^\"'\\\\ ]*)"))
    };

    QString direct;
    for (const QRegularExpression &re : patterns) {
        const auto m = re.match(html);
        if (m.hasMatch()) { direct = m.captured(1); break; }
    }
    if (direct.contains(QLatin1String("\\/")))
        direct.replace(QLatin1String("\\/"), QLatin1String("/"));

    if (direct.isEmpty()) {
        emit failed(serviceId(), source,
                    tr("%1: no stream found on the page").arg(serviceId()));
        return;
    }

    const bool hls = direct.contains(QLatin1String(".m3u8"));
    emit resolved(serviceId(), source, title, QString(), QString(), direct,
                  hls ? QStringLiteral("application/x-mpegURL") : QStringLiteral("video/mp4"),
                  QString(), hls ? QStringLiteral("m3u8") : QStringLiteral("mp4"));
}

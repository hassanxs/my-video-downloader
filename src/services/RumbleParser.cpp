#include "RumbleParser.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>

RumbleParser::RumbleParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

bool RumbleParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    return host == QLatin1String("rumble.com") || host.endsWith(QLatin1String(".rumble.com"));
}

void RumbleParser::resolve(const QUrl &url)
{
    m_source = url;

    // /embed/<id>/ or /v<id>-slug.html (or /v<id>.html)
    static const QRegularExpression embedRe(QStringLiteral("/embed/([A-Za-z0-9]+)"));
    static const QRegularExpression videoRe(QStringLiteral("/v([A-Za-z0-9]+)(?:[-.]|$)"));

    QString videoId;
    const auto em = embedRe.match(url.toString());
    if (em.hasMatch())
        videoId = em.captured(1);
    else {
        const auto vm = videoRe.match(url.path());
        if (vm.hasMatch())
            videoId = vm.captured(1);
    }

    if (videoId.isEmpty()) {
        emit failed(serviceId(), url, tr("Not a Rumble video link"));
        return;
    }

    const QUrl embedUrl(QStringLiteral("https://rumble.com/embed/") + videoId + QStringLiteral("/"));
    QNetworkRequest request(embedUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                                     "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0 Safari/537.36"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &RumbleParser::onFinished);
}

void RumbleParser::onFinished()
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
    static const QRegularExpression titleRe(QStringLiteral("<title>([^<]*)</title>"));
    const auto tm = titleRe.match(html);
    if (tm.hasMatch())
        title = tm.captured(1).trimmed().remove(QLatin1String("- Rumble"), Qt::CaseInsensitive).trimmed();

    // The embed page embeds the stream as "ua": { "mp4": { "url": "..." } }.
    QString directUrl;
    static const QRegularExpression urlRe(
        QStringLiteral("\"url\"\\s*:\\s*\"(https?://[^\"]+\\.mp4[^\"]*)\""));
    auto it = urlRe.globalMatch(html);
    while (it.hasNext()) {
        const auto m = it.next();
        QString candidate = m.captured(1);
        candidate.replace(QLatin1String("\\/"), QLatin1String("/"));
        if (directUrl.isEmpty() || candidate.contains(QLatin1String("720p")))
            directUrl = candidate;
    }

    if (directUrl.isEmpty()) {
        emit failed(serviceId(), source, tr("No MP4 stream found on the Rumble page"));
        return;
    }

    emit resolved(serviceId(), source, title, QString(), QString(), directUrl,
                  QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
}

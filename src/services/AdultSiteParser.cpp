#include "AdultSiteParser.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>

AdultSiteParser::AdultSiteParser(const Config &config, QNetworkAccessManager *nam,
                                 QObject *parent)
    : ServiceParser(parent)
    , m_config(config)
    , m_nam(nam)
{
}

bool AdultSiteParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    for (const QString &h : m_config.hosts) {
        if (host == h || host.endsWith(QLatin1Char('.') + h))
            return true;
    }
    return false;
}

void AdultSiteParser::resolve(const QUrl &url)
{
    // Only /video... paths carry media.
    if (url.path().contains(QLatin1String("/video")) == false
        && !url.path().contains(QLatin1String("/videos/"))) {
        emit failed(serviceId(), url, tr("Not a %1 video link").arg(serviceId()));
        return;
    }

    m_source = url;
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                                     "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0 Safari/537.36"));
    request.setRawHeader("Accept-Language", "en-US,en;q=0.9");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &AdultSiteParser::onFinished);
}

void AdultSiteParser::onFinished()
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
        QStringLiteral("<meta\\s+(?:property=\"og:title\"|name=\"twitter:title\")\\s+"
                       "content=\"([^\"]+)\""));
    const auto tm = titleRe.match(html);
    if (tm.hasMatch())
        title = tm.captured(1).trimmed();

    // Priority order mirrors what the pages expose: html5player setters first,
    // then JSON-ish content/videoUrl fields, then any MP4 URL.
    static const QList<QRegularExpression> patterns = {
        QRegularExpression(QStringLiteral("setVideoUrlHigh\\('([^']+)\\'\\)")),
        QRegularExpression(QStringLiteral("setVideoUrlLow\\('([^']+)\\'\\)")),
        QRegularExpression(QStringLiteral("\"contentUrl\"\\s*:\\s*\"([^\"]+\\.mp4[^\"]*)\"")),
        QRegularExpression(QStringLiteral("\"videoUrl\"\\s*:\\s*\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("(https?://[^\"'\\\\ ]+\\.mp4[^\"'\\\\ ]*)"))
    };

    QString directUrl;
    for (const QRegularExpression &re : patterns) {
        const auto m = re.match(html);
        if (m.hasMatch()) {
            directUrl = m.captured(1);
            break;
        }
    }
    if (directUrl.contains(QLatin1String("\\/")))
        directUrl.replace(QLatin1String("\\/"), QLatin1String("/"));

    if (directUrl.isEmpty()) {
        emit failed(serviceId(), source,
                    tr("No MP4 stream found on the %1 page").arg(serviceId()));
        return;
    }

    emit resolved(serviceId(), source, title, QString(), QString(), directUrl,
                  QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
}

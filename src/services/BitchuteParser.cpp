#include "BitchuteParser.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QList>

BitchuteParser::BitchuteParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

bool BitchuteParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    return host == QLatin1String("bitchute.com")
           || host.endsWith(QLatin1String(".bitchute.com"));
}

void BitchuteParser::resolve(const QUrl &url)
{
    m_source = url;
    const QStringList parts = url.path().split(QLatin1Char('/'), Qt::SkipEmptyParts);
    QString videoId;
    for (int i = 0; i + 1 < parts.size(); ++i) {
        if (parts.at(i) == QLatin1String("video")) {
            videoId = parts.at(i + 1);
            break;
        }
    }
    if (videoId.isEmpty() && !parts.isEmpty())
        videoId = parts.last();

    if (videoId.isEmpty()) {
        emit failed(serviceId(), url, tr("Not a BitChute video link"));
        return;
    }

    const QUrl embedUrl(QStringLiteral("https://www.bitchute.com/embed/") + videoId + QStringLiteral("/"));
    QNetworkRequest request(embedUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                                     "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0 Safari/537.36"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(25000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &BitchuteParser::onFinished);
}

void BitchuteParser::onFinished()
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

    QString directUrl;
    static const QList<QRegularExpression> patterns = {
        QRegularExpression(QStringLiteral("\"source\"\\s*:\\s*\"(https?://[^\"]+\\.mp4[^\"]*)\"")),
        QRegularExpression(QStringLiteral("<meta\\s+property=\"og:video\"\\s+content=\"([^\"]+)\"")),
        QRegularExpression(QStringLiteral("(https?://[^\"'\\\\ ]+\\.mp4[^\"'\\\\ ]*)"))
    };
    for (const QRegularExpression &re : patterns) {
        const auto m = re.match(html);
        if (m.hasMatch()) { directUrl = m.captured(1); break; }
    }

    if (directUrl.isEmpty()) {
        emit failed(serviceId(), source, tr("No MP4 stream found on the BitChute page"));
        return;
    }

    emit resolved(serviceId(), source, title, QString(), QString(), directUrl,
                  QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
}

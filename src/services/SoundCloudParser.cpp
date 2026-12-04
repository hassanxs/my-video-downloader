#include "SoundCloudParser.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>

SoundCloudParser::SoundCloudParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

bool SoundCloudParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    return host == QLatin1String("soundcloud.com") || host.endsWith(QLatin1String(".soundcloud.com"));
}

void SoundCloudParser::resolve(const QUrl &url)
{
    m_source = url;
    if (!m_clientId.isEmpty()) {
        issueResolve();
        return;
    }

    auto request = QNetworkRequest(QUrl(QStringLiteral("https://soundcloud.com/")));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &SoundCloudParser::onClientIdPageFinished);
}

void SoundCloudParser::issueResolve()
{
    const QString endpoint = QStringLiteral("https://api-v2.soundcloud.com/resolve?url=")
                             + QString::fromUtf8(QUrl::toPercentEncoding(m_source.toString()))
                             + QStringLiteral("&client_id=")
                             + QString::fromUtf8(QUrl::toPercentEncoding(m_clientId));
    auto request = QNetworkRequest{QUrl(endpoint)};
    request.setRawHeader("Origin", "https://soundcloud.com");
    request.setRawHeader("Referer", "https://soundcloud.com/");
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &SoundCloudParser::onResolveReplyFinished);
}

void SoundCloudParser::onClientIdPageFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;
    const QString html = QString::fromUtf8(reply->readAll());
    reply->deleteLater();

    m_bundles.clear();
    const QRegularExpression re(QStringLiteral("https://a-v2\\.sndcdn\\.com/assets/[^\"'>]+\\.js"));
    auto it = re.globalMatch(html);
    while (it.hasNext())
        m_bundles.append(it.next().captured(0));
    m_bundles.removeDuplicates();
    m_bundleIndex = 0;

    if (m_bundles.isEmpty()) {
        emit failed(serviceId(), m_source, tr("SoundCloud: player bundle not found"));
        return;
    }
    auto request = QNetworkRequest(QUrl(m_bundles.first()));
    request.setTransferTimeout(20000);
    QNetworkReply *bundle = m_nam->get(request);
    connect(bundle, &QNetworkReply::finished, this, &SoundCloudParser::onClientIdBundleFinished);
}

void SoundCloudParser::onClientIdBundleFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;
    const QString js = QString::fromUtf8(reply->readAll());
    reply->deleteLater();

    const QRegularExpression re(QStringLiteral("client_id\\s*[:=]\\s*[\"']([A-Za-z0-9_-]{20,})[\"']"));
    const auto m = re.match(js);
    if (m.hasMatch()) {
        m_clientId = m.captured(1);
        issueResolve();
        return;
    }

    ++m_bundleIndex;
    if (m_bundleIndex < m_bundles.size()) {
        auto request = QNetworkRequest(QUrl(m_bundles.at(m_bundleIndex)));
        request.setTransferTimeout(20000);
        QNetworkReply *bundle = m_nam->get(request);
        connect(bundle, &QNetworkReply::finished, this, &SoundCloudParser::onClientIdBundleFinished);
    } else {
        emit failed(serviceId(), m_source, tr("SoundCloud: client_id not found"));
    }
}

void SoundCloudParser::onResolveReplyFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;

    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), m_source, tr("SoundCloud resolve failed: %1").arg(err));
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();
    if (!doc.isObject()) {
        emit failed(serviceId(), m_source, tr("SoundCloud: invalid response"));
        return;
    }

    m_track = doc.object();
    const QJsonArray trs = m_track.value(QStringLiteral("media")).toObject()
                              .value(QStringLiteral("transcodings")).toArray();
    if (trs.isEmpty()) {
        emit failed(serviceId(), m_source, tr("SoundCloud: no transcodings"));
        return;
    }

    QJsonObject chosen = trs.first().toObject();
    for (const QJsonValue &v : trs) {
        const QJsonObject t = v.toObject();
        if (t.value(QStringLiteral("protocol")).toString() == QLatin1String("progressive")) {
            chosen = t;
            break;
        }
    }

    QString url = chosen.value(QStringLiteral("url")).toString();
    if (url.indexOf(QLatin1String("client_id=")) < 0)
        url += (url.contains(QLatin1Char('?')) ? QLatin1Char('&') : QLatin1Char('?'))
               + QStringLiteral("client_id=") + QString::fromUtf8(QUrl::toPercentEncoding(m_clientId));

    auto request = QNetworkRequest{QUrl(url)};
    request.setRawHeader("Origin", "https://soundcloud.com");
    request.setRawHeader("Referer", "https://soundcloud.com/");
    request.setTransferTimeout(20000);
    QNetworkReply *stream = m_nam->get(request);
    connect(stream, &QNetworkReply::finished, this, &SoundCloudParser::onStreamReplyFinished);
}

void SoundCloudParser::onStreamReplyFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;

    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), m_source, tr("SoundCloud stream failed: %1").arg(err));
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();
    const QJsonObject o = doc.object();
    const QString streamUrl = o.value(QStringLiteral("url")).toString();
    if (streamUrl.isEmpty()) {
        emit failed(serviceId(), m_source, tr("SoundCloud: no stream URL"));
        return;
    }

    const QString title = m_track.value(QStringLiteral("title")).toString();
    const QString author = m_track.value(QStringLiteral("user")).toObject()
                              .value(QStringLiteral("username")).toString();
    const QString art = m_track.value(QStringLiteral("artwork_url")).toString();

    // SoundCloud serves HLS; mark the mime so the manager can route it.
    emit resolved(serviceId(), m_source, title, author, art, streamUrl,
                  QStringLiteral("application/x-mpegURL"), QString(), QStringLiteral("m3u8"));
}

#include "OEmbedMetadataParser.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>

OEmbedMetadataParser::OEmbedMetadataParser(const Config &config, QNetworkAccessManager *nam,
                                           QObject *parent)
    : ServiceParser(parent)
    , m_config(config)
    , m_nam(nam)
{
}

bool OEmbedMetadataParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    for (const QString &h : m_config.hosts) {
        if (host == h || host.endsWith(QLatin1Char('.') + h))
            return true;
    }
    return false;
}

void OEmbedMetadataParser::resolve(const QUrl &url)
{
    m_source = url;
    QString endpoint = m_config.endpoint;
    endpoint.replace(QStringLiteral("{url}"), QUrl::toPercentEncoding(url.toString()));
    const QUrl u(endpoint);
    QNetworkRequest request(u);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &OEmbedMetadataParser::onFinished);
}

void OEmbedMetadataParser::onFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;

    const QUrl source = m_source;
    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), source, err);
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();
    if (!doc.isObject()) {
        emit failed(serviceId(), source, tr("Invalid oEmbed response"));
        return;
    }

    const QJsonObject o = doc.object();
    const QString type = o.value(QStringLiteral("type")).toString();
    const QString title = o.value(QStringLiteral("title")).toString();
    const QString author = o.value(QStringLiteral("author_name")).toString();
    const QString thumbnail = o.value(QStringLiteral("thumbnail_url")).toString();

    if (type == QLatin1String("photo")) {
        QString photoUrl = o.value(QStringLiteral("url")).toString();
        if (photoUrl.isEmpty())
            photoUrl = o.value(QStringLiteral("web_page")).toString();
        if (!photoUrl.isEmpty()) {
            emit resolved(serviceId(), source, title, author, thumbnail,
                          photoUrl, QStringLiteral("image/jpeg"), QString(), QStringLiteral("jpg"));
            return;
        }
    }

    emit failed(serviceId(), source,
                tr("%1: direct stream extraction is not implemented yet").arg(serviceId()));
}

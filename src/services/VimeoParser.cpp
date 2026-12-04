#include "VimeoParser.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>

VimeoParser::VimeoParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

QString VimeoParser::extractVideoId(const QUrl &url)
{
    const QStringList parts = url.path().split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &p : parts) {
        if (QRegularExpression(QStringLiteral("^\\d+$")).match(p).hasMatch())
            return p;
    }
    return QString();
}

bool VimeoParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    return (host == QLatin1String("vimeo.com") || host.endsWith(QLatin1String(".vimeo.com")))
           && !extractVideoId(url).isEmpty();
}

void VimeoParser::resolve(const QUrl &url)
{
    const QString id = extractVideoId(url);
    if (id.isEmpty()) {
        emit failed(serviceId(), url, tr("Not a Vimeo video link"));
        return;
    }
    m_source = url;

    const QUrl configUrl(QStringLiteral("https://player.vimeo.com/video/") + id + QStringLiteral("/config"));
    QNetworkRequest request(configUrl);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &VimeoParser::onFinished);
}

void VimeoParser::onFinished()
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
        emit failed(serviceId(), source, tr("Invalid Vimeo response"));
        return;
    }

    const QJsonObject root = doc.object();
    const QJsonObject video = root.value(QStringLiteral("video")).toObject();
    const QString title = video.value(QStringLiteral("title")).toString();
    const QJsonObject owner = video.value(QStringLiteral("owner")).toObject();
    const QString author = owner.value(QStringLiteral("name")).toString();

    // Thumbnail: pick the largest from video.thumbs
    QString thumbnail;
    int bestThumb = -1;
    const QJsonArray thumbs = video.value(QStringLiteral("thumbs")).toArray();
    for (const QJsonValue &v : thumbs) {
        const QJsonObject t = v.toObject();
        const int width = t.value(QStringLiteral("width")).toString().toInt();
        if (width > bestThumb) {
            bestThumb = width;
            thumbnail = t.value(QStringLiteral("_base")).toString();
            if (thumbnail.isEmpty())
                thumbnail = t.value(QStringLiteral("url")).toString();
        }
    }

    // Progressive streams: request.files.progressive
    const QJsonArray progressive = root.value(QStringLiteral("request")).toObject()
                                       .value(QStringLiteral("files")).toObject()
                                       .value(QStringLiteral("progressive")).toArray();
    QJsonObject chosen;
    int bestWidth = -1;
    for (const QJsonValue &v : progressive) {
        const QJsonObject f = v.toObject();
        const int width = f.value(QStringLiteral("width")).toInt();
        if (width > bestWidth) { bestWidth = width; chosen = f; }
    }

    if (chosen.isEmpty()) {
        emit failed(serviceId(), source, tr("No progressive Vimeo stream"));
        return;
    }

    const QString directUrl = chosen.value(QStringLiteral("url")).toString();
    const QString mime = chosen.value(QStringLiteral("mime")).toString();
    const QString quality = QString::number(chosen.value(QStringLiteral("height")).toInt()) + QLatin1Char('p');
    const QString container = mime.contains(QStringLiteral("mp4")) ? QStringLiteral("mp4") : QStringLiteral("mp4");

    emit resolved(serviceId(), source, title, author, thumbnail, directUrl, mime, quality, container);
}

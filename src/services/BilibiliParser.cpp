#include "BilibiliParser.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>

BilibiliParser::BilibiliParser(QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_nam(nam)
{
}

QString BilibiliParser::extractBvId(const QUrl &url)
{
    const QRegularExpression re(QStringLiteral("BV[0-9A-Za-z]{10}"));
    const auto m = re.match(url.toString());
    return m.hasMatch() ? m.captured(0) : QString();
}

bool BilibiliParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    return host == QLatin1String("bilibili.com") || host == QLatin1String("b23.tv")
           || host.endsWith(QLatin1String(".bilibili.com"));
}

void BilibiliParser::resolve(const QUrl &url)
{
    m_source = url;
    m_bvid = extractBvId(url);
    if (m_bvid.isEmpty()) {
        emit failed(serviceId(), url, tr("Bilibili: cannot find BV id"));
        return;
    }

    auto request = QNetworkRequest(QUrl(QStringLiteral("https://api.bilibili.com/x/web-interface/view?bvid=") + m_bvid));
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                                      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36");
    request.setRawHeader("Referer", "https://www.bilibili.com/");
    request.setRawHeader("Cookie", "buvid3=00000000000000000000000000000000Infoc");
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this, &BilibiliParser::onViewFinished);
}

void BilibiliParser::onViewFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;

    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), m_source, tr("Bilibili view failed: %1").arg(err));
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();
    const QJsonObject o = doc.object();
    if (o.value(QStringLiteral("code")).toInt() != 0) {
        emit failed(serviceId(), m_source,
                    tr("Bilibili: %1").arg(o.value(QStringLiteral("message")).toString()));
        return;
    }

    const QJsonObject data = o.value(QStringLiteral("data")).toObject();
    m_cid = data.value(QStringLiteral("cid")).toVariant().toLongLong();

    const QString playEndpoint = QStringLiteral("https://api.bilibili.com/x/player/playurl?bvid=")
                                 + m_bvid + QStringLiteral("&cid=") + QString::number(m_cid)
                                 + QStringLiteral("&qn=64&fnval=16&type=");
    auto request = QNetworkRequest(QUrl(playEndpoint));
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                                      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36");
    request.setRawHeader("Referer", (QStringLiteral("https://www.bilibili.com/video/") + m_bvid + QStringLiteral("/")).toUtf8());
    request.setRawHeader("Cookie", "buvid3=00000000000000000000000000000000Infoc");
    request.setTransferTimeout(20000);
    QNetworkReply *play = m_nam->get(request);
    connect(play, &QNetworkReply::finished, this, &BilibiliParser::onPlayUrlFinished);
}

void BilibiliParser::onPlayUrlFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;

    if (reply->error() != QNetworkReply::NoError) {
        const QString err = reply->errorString();
        reply->deleteLater();
        emit failed(serviceId(), m_source, tr("Bilibili playurl failed: %1").arg(err));
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();
    const QJsonObject o = doc.object();
    if (o.value(QStringLiteral("code")).toInt() != 0) {
        emit failed(serviceId(), m_source,
                    tr("Bilibili: %1").arg(o.value(QStringLiteral("message")).toString()));
        return;
    }

    const QJsonObject data = o.value(QStringLiteral("data")).toObject();
    const QJsonArray durl = data.value(QStringLiteral("durl")).toArray();
    if (!durl.isEmpty()) {
        const QString direct = durl.first().toObject().value(QStringLiteral("url")).toString();
        emit resolved(serviceId(), m_source, QString(), QString(), QString(), direct,
                      QStringLiteral("video/mp4"), QString(), QStringLiteral("mp4"));
        return;
    }

    if (data.contains(QStringLiteral("dash"))) {
        emit failed(serviceId(), m_source, tr("Bilibili: DASH only (needs media pipeline)"));
        return;
    }

    emit failed(serviceId(), m_source, tr("Bilibili: no stream"));
}

#include "SubscriptionManager.h"
#include "Settings.h"
#include "Database.h"
#include "DownloadManager.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QUuid>
#include <QXmlStreamReader>
#include <QRegularExpression>
#include <QDateTime>
#include <cstdio>

SubscriptionManager::SubscriptionManager(Settings *settings, Database *database,
                                         DownloadManager *downloadManager, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_database(database)
    , m_downloadManager(downloadManager)
    , m_nam(new QNetworkAccessManager(this))
{
    QSettings s;
    m_checkIntervalMinutes = qBound(5, s.value(QStringLiteral("subscriptionCheckInterval"), 30).toInt(), 24 * 60);

    load();

    m_timer = new QTimer(this);
    m_timer->setInterval(qMax(1, m_checkIntervalMinutes) * 60 * 1000);
    connect(m_timer, &QTimer::timeout, this, [this]() { checkNow(QString()); });
    m_timer->start();
}

SubscriptionManager::~SubscriptionManager() = default;

void SubscriptionManager::load()
{
    m_subscriptions = m_database ? m_database->loadSubscriptions() : QVariantList();
}

void SubscriptionManager::persist(const QVariantMap &values) const
{
    if (!m_database)
        return;
    m_database->saveSubscription(values);
}

void SubscriptionManager::setCheckIntervalMinutes(int minutes)
{
    minutes = qBound(5, minutes, 24 * 60);
    if (m_checkIntervalMinutes == minutes)
        return;
    m_checkIntervalMinutes = minutes;
    QSettings().setValue(QStringLiteral("subscriptionCheckInterval"), minutes);
    if (m_timer)
        m_timer->setInterval(minutes * 60 * 1000);
    emit checkIntervalMinutesChanged();
}

QString SubscriptionManager::detectService(const QString &url)
{
    const QString host = QUrl(url).host();
    if (host.contains(QStringLiteral("youtube")) || host.contains(QStringLiteral("youtu.be")))
        return QStringLiteral("youtube");
    if (host.contains(QStringLiteral("soundcloud")))
        return QStringLiteral("soundcloud");
    if (host.contains(QStringLiteral("vimeo")))
        return QStringLiteral("vimeo");
    if (host.contains(QStringLiteral("bilibili")))
        return QStringLiteral("bilibili");
    if (host.contains(QStringLiteral("tiktok")))
        return QStringLiteral("tiktok");
    if (host.contains(QStringLiteral("dailymotion")))
        return QStringLiteral("dailymotion");
    return QStringLiteral("web");
}

QString SubscriptionManager::extractVideoId(const QString &html)
{
    static const QRegularExpression re(QStringLiteral("\"videoId\"\\s*:\\s*\"([A-Za-z0-9_-]{11})\""));
    const auto m = re.match(html);
    if (m.hasMatch())
        return m.captured(1);
    static const QRegularExpression watchRe(QStringLiteral("watch\\?v=([A-Za-z0-9_-]{11})"));
    const auto w = watchRe.match(html);
    return w.hasMatch() ? w.captured(1) : QString();
}

void SubscriptionManager::add(const QString &url)
{
    const QString trimmed = url.trimmed();
    const QUrl parsed(trimmed);
    if (!parsed.isValid() || parsed.scheme().isEmpty()) {
        emit message(tr("Invalid link"), tr("The subscription link is not valid."),
                     QStringLiteral("error"));
        return;
    }
    for (const QVariant &existing : m_subscriptions) {
        if (existing.toMap().value(QStringLiteral("url")).toString() == trimmed) {
            emit message(tr("Already subscribed"), trimmed, QStringLiteral("info"));
            return;
        }
    }

    QVariantMap sub;
    sub.insert(QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces));
    sub.insert(QStringLiteral("url"), trimmed);
    sub.insert(QStringLiteral("serviceId"), detectService(trimmed));
    sub.insert(QStringLiteral("title"), parsed.host());
    sub.insert(QStringLiteral("lastKey"), QString());
    sub.insert(QStringLiteral("lastChecked"), QString());
    sub.insert(QStringLiteral("autoDownload"), 1);
    sub.insert(QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));

    persist(sub);
    m_subscriptions.prepend(sub);
    emit changed();
    emit message(tr("Subscribed"), trimmed, QStringLiteral("done"));

    // Resolve the title / first item right away when possible.
    checkSubscription(sub);
}

void SubscriptionManager::remove(const QString &id)
{
    if (!m_database || !m_database->removeSubscription(id))
        return;
    for (int i = 0; i < m_subscriptions.size(); ++i) {
        if (m_subscriptions.at(i).toMap().value(QStringLiteral("id")).toString() == id) {
            m_subscriptions.removeAt(i);
            break;
        }
    }
    emit changed();
}

void SubscriptionManager::setAutoDownload(const QString &id, bool enabled)
{
    for (int i = 0; i < m_subscriptions.size(); ++i) {
        QVariantMap sub = m_subscriptions.at(i).toMap();
        if (sub.value(QStringLiteral("id")).toString() != id)
            continue;
        sub.insert(QStringLiteral("autoDownload"), enabled ? 1 : 0);
        persist(sub);
        m_subscriptions.replace(i, sub);
        emit changed();
        return;
    }
}

QVariantMap SubscriptionManager::get(const QString &id) const
{
    for (const QVariant &v : m_subscriptions) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("id")).toString() == id)
            return m;
    }
    return QVariantMap();
}

void SubscriptionManager::checkNow(const QString &id)
{
    if (!id.isEmpty()) {
        checkSubscription(get(id));
        return;
    }
    for (const QVariant &v : m_subscriptions)
        checkSubscription(v.toMap());
}

void SubscriptionManager::checkSubscription(const QVariantMap &sub)
{
    const QString id = sub.value(QStringLiteral("id")).toString();
    const QString url = sub.value(QStringLiteral("url")).toString();
    const QString service = sub.value(QStringLiteral("serviceId")).toString();

    if (service != QLatin1String("youtube")) {
        // Only YouTube has a public, dependency-free channel feed today.
        QVariantMap updated = sub;
        updated.insert(QStringLiteral("lastChecked"),
                       QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        persist(updated);
        for (int i = 0; i < m_subscriptions.size(); ++i) {
            if (m_subscriptions.at(i).toMap().value(QStringLiteral("id")).toString() == id) {
                m_subscriptions.replace(i, updated);
                break;
            }
        }
        emit changed();
        emit message(tr("Subscriptions"),
                     tr("%1 subscriptions are recognised but automatic checks are "
                        "only implemented for YouTube yet.")
                     .arg(service), QStringLiteral("info"));
        return;
    }

    // Work out what to fetch: the channel feed when we have a channel id,
    // otherwise the page itself.
    QString feedUrl;
    const QRegularExpression channelRe(QStringLiteral("channel/(UC[A-Za-z0-9_-]{22})"));
    const auto cm = channelRe.match(url);
    if (cm.hasMatch())
        feedUrl = QStringLiteral("https://www.youtube.com/feeds/videos.xml?channel_id=")
                  + cm.captured(1);

    QNetworkRequest request(QUrl(feedUrl.isEmpty() ? url : feedUrl));
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64)"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(20000);

    QNetworkReply *reply = m_nam->get(request);
    reply->setProperty("subscriptionId", id);
    reply->setProperty("isFeed", !feedUrl.isEmpty());
    connect(reply, &QNetworkReply::finished, this, &SubscriptionManager::onReplyFinished);
}

void SubscriptionManager::onReplyFinished()
{
    auto *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply)
        return;
    const QString id = reply->property("subscriptionId").toString();
    const bool isFeed = reply->property("isFeed").toBool();
    const QVariantMap sub = get(id);
    reply->deleteLater();

    if (sub.isEmpty())
        return;

    if (reply->error() != QNetworkReply::NoError) {
        handleCheckResult(id, QString(), QString(),
                          tr("Network error: %1").arg(reply->errorString()));
        return;
    }

    const QString html = QString::fromUtf8(reply->readAll());

    if (isFeed) {
        QXmlStreamReader xml(html);
        QString channelTitle;
        QString videoId;
        while (!xml.atEnd() && videoId.isEmpty()) {
            xml.readNext();
            if (xml.isStartElement()) {
                if (xml.name() == QLatin1String("title") && channelTitle.isEmpty())
                    channelTitle = xml.readElementText().trimmed();
                else if (xml.name() == QLatin1String("id")) {
                    const QString text = xml.readElementText();
                    const auto idx = text.lastIndexOf(QLatin1String("yt:video:"));
                    if (idx >= 0)
                        videoId = text.mid(idx + 9);
                }
            }
        }
        if (videoId.isEmpty()) {
            handleCheckResult(id, QString(), channelTitle,
                              tr("Channel feed contained no videos"));
            return;
        }
        handleCheckResult(id, videoId, channelTitle, QString());
        return;
    }

    // Page mode: find the real channel id, then use its feed.
    static const QList<QRegularExpression> channelRes = {
        QRegularExpression(QStringLiteral("\"externalId\"\\s*:\\s*\"(UC[A-Za-z0-9_-]{22})\"")),
        QRegularExpression(QStringLiteral("rel=\"canonical\" href=\"https://www\\.youtube\\.com/channel/(UC[A-Za-z0-9_-]{22})\"")),
        QRegularExpression(QStringLiteral("<meta itemprop=\"identifier\" content=\"(UC[A-Za-z0-9_-]{22})\"")),
        QRegularExpression(QStringLiteral("\"channelId\"\\s*:\\s*\"(UC[A-Za-z0-9_-]{22})\"")),
    };
    QString channelId;
    for (const QRegularExpression &re : channelRes) {
        const auto m = re.match(html);
        if (m.hasMatch()) { channelId = m.captured(1); break; }
    }
    if (!channelId.isEmpty()) {
        QNetworkRequest request(QUrl(QStringLiteral(
            "https://www.youtube.com/feeds/videos.xml?channel_id=") + channelId));
        request.setHeader(QNetworkRequest::UserAgentHeader,
                          QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64)"));
        request.setTransferTimeout(20000);
        QNetworkReply *next = m_nam->get(request);
        next->setProperty("subscriptionId", id);
        next->setProperty("isFeed", true);
        connect(next, &QNetworkReply::finished, this, &SubscriptionManager::onReplyFinished);
        return;
    }

    const QString videoId = extractVideoId(html);
    if (videoId.isEmpty())
        handleCheckResult(id, QString(), QString(), tr("Could not read this YouTube page"));
    else
        handleCheckResult(id, videoId, QString(), QString());
}

void SubscriptionManager::handleCheckResult(const QString &id, const QString &videoId,
                                            const QString &title, const QString &error)
{
    QVariantMap sub = get(id);
    if (sub.isEmpty())
        return;

    sub.insert(QStringLiteral("lastChecked"),
               QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (!title.isEmpty())
        sub.insert(QStringLiteral("title"), title);

    if (!error.isEmpty()) {
        persist(sub);
        replaceSubscription(id, sub);
        emit changed();
        if (qEnvironmentVariableIsSet("MVD_DEBUG_SUB"))
            fprintf(stderr, "SUB check error: %s\n", qPrintable(error));
        emit message(tr("Subscription"), error, QStringLiteral("error"));
        return;
    }

    const QString lastKey = sub.value(QStringLiteral("lastKey")).toString();
    if (lastKey.isEmpty()) {
        // First run: record the current item without downloading it.
        sub.insert(QStringLiteral("lastKey"), videoId);
        persist(sub);
        replaceSubscription(id, sub);
        emit changed();
        emit message(tr("Subscription"), tr("Subscribed — latest item recorded."),
                     QStringLiteral("done"));
        return;
    }

    if (videoId == lastKey) {
        persist(sub);
        replaceSubscription(id, sub);
        emit changed();
        return;
    }

    sub.insert(QStringLiteral("lastKey"), videoId);
    persist(sub);
    replaceSubscription(id, sub);
    emit changed();

    const bool autoDownload = sub.value(QStringLiteral("autoDownload"), 1).toInt() != 0;
    const QString watchUrl = QStringLiteral("https://www.youtube.com/watch?v=") + videoId;
    if (autoDownload) {
        m_downloadManager->pasteUrl(watchUrl);
    } else {
        emit message(tr("New item"), watchUrl, QStringLiteral("info"));
    }
}

void SubscriptionManager::replaceSubscription(const QString &id, const QVariantMap &updated)
{
    for (int i = 0; i < m_subscriptions.size(); ++i) {
        if (m_subscriptions.at(i).toMap().value(QStringLiteral("id")).toString() == id) {
            m_subscriptions.replace(i, updated);
            return;
        }
    }
}

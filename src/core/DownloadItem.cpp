#include "DownloadItem.h"

#include <QDateTime>
#include <QUuid>

DownloadItem::DownloadItem(QObject *parent)
    : QObject(parent)
    , m_id(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , m_createdAt(QDateTime::currentDateTimeUtc())
{
}

QString DownloadItem::stateString() const
{
    switch (m_state) {
    case Queued: return QStringLiteral("Queued");
    case Downloading: return QStringLiteral("Downloading");
    case Paused: return QStringLiteral("Paused");
    case Finished: return QStringLiteral("Finished");
    case Error: return QStringLiteral("Error");
    case Canceled: return QStringLiteral("Canceled");
    }
    return QStringLiteral("Unknown");
}

double DownloadItem::progress() const
{
    if (m_bytesTotal <= 0)
        return 0.0;
    return 100.0 * double(m_bytesReceived) / double(m_bytesTotal);
}

void DownloadItem::setUrl(const QString &url)
{
    if (m_url == url) return;
    m_url = url;
    emit changed();
}

void DownloadItem::setFolder(const QString &folder)
{
    if (m_folder == folder) return;
    m_folder = folder;
    emit changed();
}

void DownloadItem::setState(State state)
{
    if (m_state == state) return;
    m_state = state;
    emit changed();
}

QVariantMap DownloadItem::toMap() const
{
    QVariantMap m;
    m.insert(QStringLiteral("id"), m_id);
    m.insert(QStringLiteral("url"), m_url);
    m.insert(QStringLiteral("title"), m_title);
    m.insert(QStringLiteral("fileName"), m_fileName);
    m.insert(QStringLiteral("folder"), m_folder);
    m.insert(QStringLiteral("state"), int(m_state));
    m.insert(QStringLiteral("bytesReceived"), m_bytesReceived);
    m.insert(QStringLiteral("bytesTotal"), m_bytesTotal);
    m.insert(QStringLiteral("format"), m_format);
    m.insert(QStringLiteral("quality"), m_quality);
    m.insert(QStringLiteral("thumbnailUrl"), m_thumbnailUrl);
    m.insert(QStringLiteral("author"), m_author);
    m.insert(QStringLiteral("serviceId"), m_serviceId);
    m.insert(QStringLiteral("durationSeconds"), m_durationSeconds);
    m.insert(QStringLiteral("streamType"), int(m_streamType));
    m.insert(QStringLiteral("secondaryUrl"), m_secondaryUrl);
    m.insert(QStringLiteral("captionUrl"), m_captionUrl);
    m.insert(QStringLiteral("headers"), m_headers);
    m.insert(QStringLiteral("errorMessage"), m_errorMessage);
    m.insert(QStringLiteral("createdAt"), m_createdAt);
    return m;
}

DownloadItem *DownloadItem::fromMap(const QVariantMap &map, QObject *parent)
{
    auto *item = new DownloadItem(parent);
    item->m_id = map.value(QStringLiteral("id"), item->m_id).toString();
    item->m_url = map.value(QStringLiteral("url")).toString();
    item->m_title = map.value(QStringLiteral("title")).toString();
    item->m_fileName = map.value(QStringLiteral("fileName")).toString();
    item->m_folder = map.value(QStringLiteral("folder")).toString();
    item->m_state = static_cast<State>(map.value(QStringLiteral("state"), int(Queued)).toInt());
    item->m_bytesReceived = map.value(QStringLiteral("bytesReceived"), 0).toLongLong();
    item->m_bytesTotal = map.value(QStringLiteral("bytesTotal"), 0).toLongLong();
    item->m_format = map.value(QStringLiteral("format")).toString();
    item->m_quality = map.value(QStringLiteral("quality")).toString();
    item->m_thumbnailUrl = map.value(QStringLiteral("thumbnailUrl")).toString();
    item->m_author = map.value(QStringLiteral("author")).toString();
    item->m_serviceId = map.value(QStringLiteral("serviceId")).toString();
    item->m_durationSeconds = map.value(QStringLiteral("durationSeconds"), 0).toLongLong();
    item->m_streamType = static_cast<StreamType>(map.value(QStringLiteral("streamType"), int(Progressive)).toInt());
    item->m_secondaryUrl = map.value(QStringLiteral("secondaryUrl")).toString();
    item->m_captionUrl = map.value(QStringLiteral("captionUrl")).toString();
    item->m_headers = map.value(QStringLiteral("headers")).toString();
    item->m_errorMessage = map.value(QStringLiteral("errorMessage")).toString();
    item->m_createdAt = map.value(QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc()).toDateTime();
    return item;
}

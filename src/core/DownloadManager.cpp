#include "DownloadManager.h"
#include "DownloadItem.h"
#include "DownloadTask.h"
#include "Settings.h"
#include "Database.h"
#include "youtube/YouTubeEngine.h"

#include <QNetworkAccessManager>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QUrl>
#include <QRegularExpression>

DownloadManager::DownloadManager(Settings *settings, Database *database, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_database(database)
    , m_nam(new QNetworkAccessManager(this))
    , m_youtube(new YouTubeEngine(m_nam, this))
{
    connect(m_youtube, &YouTubeEngine::resolved, this, &DownloadManager::onYouTubeResolved);
    connect(m_youtube, &YouTubeEngine::failed, this, &DownloadManager::onYouTubeFailed);
    connect(m_settings, &Settings::maxConcurrentDownloadsChanged,
            this, &DownloadManager::scheduleNext);
}

DownloadManager::~DownloadManager()
{
    saveAll();
    qDeleteAll(m_tasks);
    qDeleteAll(m_items);
}

int DownloadManager::activeCount() const
{
    int n = 0;
    for (DownloadItem *i : m_items)
        if (i->state() == DownloadItem::Downloading || i->state() == DownloadItem::Queued)
            ++n;
    return n;
}

DownloadItem *DownloadManager::find(const QString &id) const
{
    for (DownloadItem *i : m_items)
        if (i->id() == id)
            return i;
    return nullptr;
}

static QString sanitizeFileName(const QString &name)
{
    QString n = name;
    n.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));
    n = n.trimmed();
    if (n.isEmpty())
        n = QStringLiteral("download");
    return n;
}

static QString deriveFileName(const QUrl &url)
{
    QString name = url.fileName();
    if (name.isEmpty())
        name = QStringLiteral("download");
    return sanitizeFileName(name);
}

void DownloadManager::pasteUrl(const QString &url)
{
    const QString trimmed = url.trimmed();
    const QUrl u(trimmed);
    if (!u.isValid() || u.scheme().isEmpty()) {
        emit toast(tr("Invalid link"), tr("The link is not valid."), QStringLiteral("error"));
        return;
    }

    if (m_youtube->isYouTubeUrl(trimmed)) {
        emit toast(tr("Resolving"), tr("Fetching video info…"), QStringLiteral("info"));
        m_youtube->resolve(trimmed);
        return;
    }

    enqueue(u.toString(), deriveFileName(u), QStringLiteral("mp4"), QString());
    emit toast(tr("Added"), tr("Download queued."), QStringLiteral("info"));
}

DownloadItem *DownloadManager::enqueue(const QString &url, const QString &title,
                                       const QString &format, const QString &quality)
{
    const QString folder = m_settings->downloadFolder();
    const QString fileName = uniqueFileName(folder, title);

    auto *item = new DownloadItem(this);
    item->setUrl(url);
    item->setTitle(fileName);
    item->setFileName(fileName);
    item->setFolder(folder);
    item->setFormat(format);
    item->setQuality(quality);

    m_items.prepend(item);
    emit itemAdded(item);
    emit itemsChanged();
    m_database->saveItem(item);

    connect(item, &DownloadItem::changed, this, [this, item]() {
        emit itemChanged(item);
        m_database->saveItem(item);
    });

    scheduleNext();
    return item;
}

void DownloadManager::onYouTubeResolved(const QString &videoId, const QString &title,
                                        const QString &author, qint64 durationSeconds,
                                        const QString &thumbnail, const QString &directUrl,
                                        const QString &mimeType, const QString &qualityLabel,
                                        const QString &container)
{
    Q_UNUSED(videoId); Q_UNUSED(author); Q_UNUSED(durationSeconds);
    Q_UNUSED(thumbnail); Q_UNUSED(mimeType);

    const QString niceTitle = sanitizeFileName(title.isEmpty() ? QStringLiteral("youtube_video") : title);
    enqueue(directUrl, niceTitle, container, qualityLabel);
    emit toast(tr("Added"), title, QStringLiteral("info"));
}

void DownloadManager::onYouTubeFailed(const QString &videoId, const QString &error)
{
    Q_UNUSED(videoId);
    emit toast(tr("YouTube"), error, QStringLiteral("error"));
}

void DownloadManager::scheduleNext()
{
    const int max = m_settings->maxConcurrentDownloads();
    int running = 0;
    for (DownloadTask *t : m_tasks)
        if (t->item()->state() == DownloadItem::Downloading)
            ++running;

    for (DownloadItem *item : m_items) {
        if (running >= max)
            break;
        if (item->state() != DownloadItem::Queued)
            continue;
        if (find(item->id()) == nullptr)
            continue;
        bool already = false;
        for (DownloadTask *t : m_tasks)
            if (t->item() == item)
                already = true;
        if (already)
            continue;

        auto *task = createTask(item);
        m_tasks.append(task);
        ++running;
        task->start();
    }
}

DownloadTask *DownloadManager::createTask(DownloadItem *item)
{
    auto *task = new DownloadTask(item, m_nam, this);
    connect(task, &DownloadTask::finished, this, &DownloadManager::onTaskFinished);
    connect(task, &DownloadTask::failed, this, &DownloadManager::onTaskFailed);
    connect(task, &DownloadTask::progress, this, &DownloadManager::onTaskProgress);
    return task;
}

void DownloadManager::pause(const QString &id)
{
    for (DownloadTask *t : m_tasks) {
        if (t->item()->id() == id) {
            t->pause();
            return;
        }
    }
    DownloadItem *item = find(id);
    if (item) item->setState(DownloadItem::Paused);
}

void DownloadManager::resume(const QString &id)
{
    for (DownloadTask *t : m_tasks) {
        if (t->item()->id() == id) {
            t->resume();
            scheduleNext();
            return;
        }
    }
    DownloadItem *item = find(id);
    if (item && item->state() == DownloadItem::Paused) {
        item->setState(DownloadItem::Queued);
        scheduleNext();
    }
}

void DownloadManager::cancel(const QString &id)
{
    for (DownloadTask *t : m_tasks) {
        if (t->item()->id() == id) {
            t->cancel();
            return;
        }
    }
    DownloadItem *item = find(id);
    if (item) item->setState(DownloadItem::Canceled);
}

void DownloadManager::remove(const QString &id)
{
    DownloadItem *item = find(id);
    if (!item) return;
    for (DownloadTask *t : m_tasks) {
        if (t->item() == item) {
            t->cancel();
            m_tasks.removeAll(t);
            t->deleteLater();
            break;
        }
    }
    m_items.removeAll(item);
    m_database->removeItem(id);
    emit itemRemoved(id);
    emit itemsChanged();
    item->deleteLater();
}

void DownloadManager::redownload(const QString &id)
{
    DownloadItem *item = find(id);
    if (!item) return;
    item->setBytesReceived(0);
    item->setBytesTotal(0);
    item->setSpeed(0);
    item->setErrorMessage(QString());
    item->setState(DownloadItem::Queued);
    scheduleNext();
}

void DownloadManager::openFolder(const QString &id)
{
    DownloadItem *item = find(id);
    if (!item) return;
    const QString path = item->folder() + QStringLiteral("/") + item->fileName();
    if (QFile::exists(path))
        QDesktopServices::openUrl(QUrl::fromLocalFile(item->folder()));
    else
        QDesktopServices::openUrl(QUrl::fromLocalFile(item->folder()));
}

void DownloadManager::clearFinished()
{
    QList<DownloadItem*> keep;
    for (DownloadItem *item : m_items) {
        if (item->state() == DownloadItem::Finished || item->state() == DownloadItem::Canceled) {
            m_database->removeItem(item->id());
            emit itemRemoved(item->id());
            item->deleteLater();
        } else {
            keep.append(item);
        }
    }
    m_items = keep;
    emit itemsChanged();
}

QString DownloadManager::uniqueFileName(const QString &folder, const QString &name) const
{
    const QFileInfo fi(name);
    const QString base = fi.completeBaseName();
    const QString suffix = fi.suffix().isEmpty() ? QString() : QStringLiteral(".") + fi.suffix();
    QString candidate = name;
    int i = 1;
    while (QFile::exists(folder + QStringLiteral("/") + candidate)
           || QFile::exists(folder + QStringLiteral("/") + candidate + QStringLiteral(".part"))) {
        candidate = base + QStringLiteral(" (%1)").arg(i++) + suffix;
    }
    return candidate;
}

void DownloadManager::onTaskFinished(DownloadTask *task)
{
    emit toast(tr("Finished"), task->item()->fileName(), QStringLiteral("done"));
    m_tasks.removeOne(task);
    task->deleteLater();
    emit itemsChanged();
    scheduleNext();
}

void DownloadManager::onTaskFailed(DownloadTask *task, const QString &error)
{
    emit toast(tr("Error"), error, QStringLiteral("error"));
    m_tasks.removeOne(task);
    task->deleteLater();
    emit itemsChanged();
    scheduleNext();
}

void DownloadManager::onTaskProgress(DownloadTask *task)
{
    emit itemChanged(task->item());
}

bool DownloadManager::loadPersisted()
{
    if (!m_database)
        return false;
    const QVariantList rows = m_database->loadItems();
    for (const QVariant &row : rows) {
        auto *item = DownloadItem::fromMap(row.toMap(), this);
        if (item->state() == DownloadItem::Downloading || item->state() == DownloadItem::Queued)
            item->setState(DownloadItem::Paused);
        m_items.append(item);
        connect(item, &DownloadItem::changed, this, [this, item]() { m_database->saveItem(item); });
    }
    emit itemsChanged();
    return true;
}

void DownloadManager::saveAll()
{
    if (!m_database) return;
    for (DownloadItem *item : m_items)
        m_database->saveItem(item);
}

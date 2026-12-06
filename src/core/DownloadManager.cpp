#include "DownloadManager.h"
#include "DownloadItem.h"
#include "DownloadTask.h"
#include "Settings.h"
#include "Database.h"
#include "youtube/YouTubeEngine.h"
#include "services/ParserRegistry.h"
#include "services/VimeoParser.h"
#include "services/OEmbedMetadataParser.h"
#include "services/StubParser.h"
#include "services/SoundCloudParser.h"
#include "services/BilibiliParser.h"
#include "services/TikTokParser.h"
#include "services/RumbleParser.h"
#include "services/AdultSiteParser.h"
#include "services/TwitchParser.h"
#include "services/BitchuteParser.h"
#include "services/PageMediaParser.h"
#include "services/RaiParser.h"
#include "services/TwitterParser.h"
#include "services/YtdlpParser.h"
#include "core/YtdlpProvisioner.h"
#include "media/FfmpegTask.h"
#include "media/MediaPipeline.h"

#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QUrl>
#include <QRegularExpression>
#include <QSettings>
#include <QDate>

DownloadManager::DownloadManager(Settings *settings, Database *database,
                                 YtdlpProvisioner *ytdlp, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_database(database)
    , m_nam(new QNetworkAccessManager(this))
    , m_youtube(new YouTubeEngine(m_nam, this))
{
    connect(m_youtube, &YouTubeEngine::resolved, this, &DownloadManager::onYouTubeResolved);
    connect(m_youtube, &YouTubeEngine::failed, this, &DownloadManager::onYouTubeFailed);
    connect(m_youtube, &YouTubeEngine::resolvedAdaptive, this, &DownloadManager::onYouTubeAdaptive);
    connect(m_settings, &Settings::maxConcurrentDownloadsChanged,
            this, &DownloadManager::scheduleNext);
    connect(m_settings, &Settings::proxyTypeChanged, this, &DownloadManager::applyProxy);
    connect(m_settings, &Settings::proxyHostChanged, this, &DownloadManager::applyProxy);
    connect(m_settings, &Settings::proxyPortChanged, this, &DownloadManager::applyProxy);
    connect(m_settings, &Settings::proxyUserChanged, this, &DownloadManager::applyProxy);
    connect(m_settings, &Settings::proxyPasswordChanged, this, &DownloadManager::applyProxy);
    applyProxy();

    QSettings s;
    m_usageDate = s.value(QStringLiteral("usageDate")).toString();
    m_itemsToday = s.value(QStringLiteral("itemsToday"), 0).toInt();
    m_bytesToday = s.value(QStringLiteral("bytesToday"), 0).toLongLong();
    rollUsageIfNeeded();

    m_parsers = new ParserRegistry(this);
    setupParsers();

    m_ytdlp = ytdlp ? ytdlp : new YtdlpProvisioner(m_settings, this);
    m_ytdlpParser = new YtdlpParser(m_settings, m_ytdlp, m_nam, this);
    m_parsers->addParser(m_ytdlpParser);

    connect(m_parsers, &ParserRegistry::resolved, this, &DownloadManager::onParserResolved);
    connect(m_parsers, &ParserRegistry::failed, this, &DownloadManager::onParserFailed);

    m_pipeline = new MediaPipeline(this);
    connect(m_pipeline, &MediaPipeline::finished, this, &DownloadManager::onPipelineFinished);
}

DownloadManager::~DownloadManager()
{
    saveAll();
    qDeleteAll(m_tasks);
    qDeleteAll(m_items);
}

void DownloadManager::setupParsers()
{
    // Full resolvers
    m_parsers->addParser(new VimeoParser(m_nam, m_parsers));
    m_parsers->addParser(new SoundCloudParser(m_nam, m_parsers));
    m_parsers->addParser(new BilibiliParser(m_nam, m_parsers));
    m_parsers->addParser(new TikTokParser(m_nam, m_parsers));
    m_parsers->addParser(new RumbleParser(m_nam, m_parsers));
    m_parsers->addParser(new TwitchParser(m_nam, m_parsers));
    m_parsers->addParser(new BitchuteParser(m_nam, m_parsers));

    // Public-page resolvers (og:video / embedded JSON), proxy-aware.
    m_parsers->addParser(new PageMediaParser(
        { QStringLiteral("niconico"), { QStringLiteral("nicovideo.jp") },
          QStringLiteral("/watch/") }, m_nam, m_parsers));
    m_parsers->addParser(new PageMediaParser(
        { QStringLiteral("naver"), { QStringLiteral("tv.naver.com"), QStringLiteral("naver.com") },
          QString() }, m_nam, m_parsers));
    m_parsers->addParser(new RaiParser(m_nam, m_parsers));
    m_parsers->addParser(new TwitterParser(m_nam, m_parsers));
    m_parsers->addParser(new PageMediaParser(
        { QStringLiteral("likee"), { QStringLiteral("likee.video"), QStringLiteral("likee.com") },
          QString() }, m_nam, m_parsers));
    m_parsers->addParser(new PageMediaParser(
        { QStringLiteral("tumblr"), { QStringLiteral("tumblr.com") }, QString() },
        m_nam, m_parsers));
    m_parsers->addParser(new PageMediaParser(
        { QStringLiteral("instagram"), { QStringLiteral("instagram.com") },
          QString() }, m_nam, m_parsers));

    // Adult platforms: page-scrape resolvers (honour the app proxy setting).
    m_parsers->addParser(new AdultSiteParser(
        { QStringLiteral("xnxx"), { QStringLiteral("xnxx.com") } }, m_nam, m_parsers));
    m_parsers->addParser(new AdultSiteParser(
        { QStringLiteral("xvideos"), { QStringLiteral("xvideos.com") } }, m_nam, m_parsers));
    m_parsers->addParser(new AdultSiteParser(
        { QStringLiteral("redtube"), { QStringLiteral("redtube.com") } }, m_nam, m_parsers));

    // oEmbed-based metadata / photo resolvers
    m_parsers->addParser(new OEmbedMetadataParser(
        { QStringLiteral("flickr"), { QStringLiteral("flickr.com") },
          QStringLiteral("https://www.flickr.com/services/oembed/?format=json&url={url}") },
        m_nam, m_parsers));
    m_parsers->addParser(new OEmbedMetadataParser(
        { QStringLiteral("facebook"), { QStringLiteral("facebook.com"), QStringLiteral("fb.watch") },
          QStringLiteral("https://www.facebook.com/plugins/post/oembed.json/?url={url}") },
        m_nam, m_parsers));
    m_parsers->addParser(new OEmbedMetadataParser(
        { QStringLiteral("dailymotion"), { QStringLiteral("dailymotion.com"), QStringLiteral("dai.ly") },
          QStringLiteral("https://www.dailymotion.com/services/oembed?format=json&url={url}") },
        m_nam, m_parsers));

    // Not implemented yet (recognised so the UI can report it clearly)
    const QList<QPair<QString, QStringList>> stubs = {
        { QStringLiteral("vine"), { QStringLiteral("vine.co") } },
        { QStringLiteral("megavideo"), { QStringLiteral("megavideo.com") } },
    };
    for (const auto &s : stubs)
        m_parsers->addParser(new StubParser({ s.first, s.second }, m_parsers));
}


void DownloadManager::applyProxy()
{
    const QString type = m_settings->proxyType();
    if (type == QLatin1String("none") || m_settings->proxyHost().isEmpty()) {
        m_nam->setProxy(QNetworkProxy(QNetworkProxy::NoProxy));
        return;
    }

    QNetworkProxy::ProxyType proxyType = QNetworkProxy::HttpProxy;
    if (type == QLatin1String("socks5"))
        proxyType = QNetworkProxy::Socks5Proxy;

    QNetworkProxy proxy(proxyType, m_settings->proxyHost(),
                        quint16(m_settings->proxyPort()),
                        m_settings->proxyUser(), m_settings->proxyPassword());
    m_nam->setProxy(proxy);
}

bool DownloadManager::canEnqueue()
{
    rollUsageIfNeeded();
    if (!m_settings->dailyLimitEnabled())
        return true;
    if (m_settings->maxItemsPerDay() > 0 && m_itemsToday >= m_settings->maxItemsPerDay())
        return false;
    if (m_settings->dailyLimitMB() > 0
        && m_bytesToday >= qint64(m_settings->dailyLimitMB()) * 1024 * 1024)
        return false;
    return true;
}

bool DownloadManager::dailyLimitReached()
{
    return !canEnqueue();
}

void DownloadManager::rollUsageIfNeeded()
{
    const QString today = QDate::currentDate().toString(Qt::ISODate);
    if (m_usageDate == today)
        return;
    m_usageDate = today;
    m_itemsToday = 0;
    m_bytesToday = 0;
    m_countedItems.clear();
    saveUsage();
}

void DownloadManager::saveUsage() const
{
    QSettings s;
    s.setValue(QStringLiteral("usageDate"), m_usageDate);
    s.setValue(QStringLiteral("itemsToday"), m_itemsToday);
    s.setValue(QStringLiteral("bytesToday"), m_bytesToday);
}

void DownloadManager::resetUsage()
{
    m_itemsToday = 0;
    m_bytesToday = 0;
    m_countedItems.clear();
    saveUsage();
    emit itemsChanged();
}

void DownloadManager::recordFinishedBytes(DownloadItem *item)
{
    rollUsageIfNeeded();
    if (!item || item->state() != DownloadItem::Finished)
        return;
    if (m_countedItems.contains(item->id()))
        return;
    m_countedItems.insert(item->id());
    m_bytesToday += qMax(qint64(0), item->bytesReceived());
    saveUsage();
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

    if (ServiceParser *parser = m_parsers->findHandler(u)) {
        emit toast(tr("Resolving"), tr("Fetching media info…"), QStringLiteral("info"));
        parser->resolve(u);
        return;
    }

    DownloadItem *direct = enqueue(u.toString(), deriveFileName(u), QStringLiteral("mp4"), QString());
    if (direct) {
        emit toast(tr("Added"), tr("Download queued."), QStringLiteral("info"));
        scheduleNext();
    }}

bool DownloadManager::supportsUrl(const QString &url) const
{
    if (url.trimmed().isEmpty())
        return false;
    if (m_youtube->isYouTubeUrl(url))
        return true;
    const QUrl u(url.trimmed());
    if (!u.isValid() || u.scheme().isEmpty())
        return false;
    return m_parsers->findHandler(u) != nullptr;
}

void DownloadManager::resolveWithYtdlp(const QString &url)
{
    const QUrl u(url.trimmed());
    if (u.isValid() && m_ytdlpParser && m_ytdlpParser->canHandle(u))
        m_ytdlpParser->resolve(u);
    else
        emit toast(tr("yt-dlp"), tr("Not available or disabled"), QStringLiteral("error"));
}

DownloadItem *DownloadManager::enqueue(const QString &url, const QString &title,
                                       const QString &format, const QString &quality,
                                       DownloadItem::StreamType streamType,
                                       qint64 durationSeconds,
                                       const QString &headers,
                                       const QString &thumbnailUrl,
                                       const QString &author,
                                       const QString &serviceId)
{
    if (!canEnqueue()) {
        emit toast(tr("Daily limit reached"),
                   tr("The client-side daily limit is active. Reset it in the "
                      "control panel or disable it in Preferences."),
                   QStringLiteral("error"));
        return nullptr;
    }

    const QString folder = m_settings->downloadFolder();
    QDir().mkpath(folder);
    QString fileName = uniqueFileName(folder, title);

    // Ensure a file extension when the source has none.
    if (QFileInfo(fileName).suffix().isEmpty()) {
        QString ext = format.isEmpty() ? QStringLiteral("mp4") : format;
        if (ext == QLatin1String("m3u8")) ext = QStringLiteral("mp4");
        if (ext == QLatin1String("mpd")) ext = QStringLiteral("mp4");
        fileName += QLatin1Char('.') + ext;
    }

    auto *item = new DownloadItem(this);
    item->setUrl(url);
    item->setTitle(title);
    item->setFileName(fileName);
    item->setFolder(folder);
    item->setFormat(format);
    item->setQuality(quality);
    item->setStreamType(streamType);
    item->setDurationSeconds(durationSeconds);
    if (!headers.isEmpty())
        item->setHeaders(headers);
    if (!thumbnailUrl.isEmpty())
        item->setThumbnailUrl(thumbnailUrl);
    if (!author.isEmpty())
        item->setAuthor(author);
    if (!serviceId.isEmpty())
        item->setServiceId(serviceId);

    m_items.prepend(item);
    ++m_itemsToday;
    saveUsage();
    emit itemAdded(item);
    emit itemsChanged();
    m_database->saveItem(item);

    connect(item, &DownloadItem::changed, this, [this, item]() {
        emit itemChanged(item);
        m_database->saveItem(item);
    });

    return item;
}

void DownloadManager::onYouTubeResolved(const QString &videoId, const QString &title,
                                        const QString &author, qint64 durationSeconds,
                                        const QString &thumbnail, const QString &directUrl,
                                        const QString &mimeType, const QString &qualityLabel,
                                        const QString &container, const QString &captionUrl)
{
    Q_UNUSED(videoId); Q_UNUSED(mimeType);

    const QString niceTitle = sanitizeFileName(title.isEmpty() ? QStringLiteral("youtube_video") : title);
    // googlevideo rejects requests without the YouTube referer (HTTP 403).
    const QString headers = QStringLiteral(
        "Referer: https://www.youtube.com/\r\n"
        "Origin: https://www.youtube.com\r\n"
        "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64)\r\n");
    DownloadItem *item = enqueue(directUrl, niceTitle, container, qualityLabel,
                                 DownloadItem::Progressive, durationSeconds,
                                 headers, thumbnail, author,
                                 QStringLiteral("youtube"));
    if (!item)
        return;
    item->setCaptionUrl(captionUrl);
    emit toast(tr("Added"), title, QStringLiteral("info"));
    scheduleNext();
}

void DownloadManager::onYouTubeAdaptive(const QString &videoId, const QString &title,
                                       const QString &author, qint64 durationSeconds,
                                       const QString &thumbnail, const QString &videoUrl,
                                       const QString &audioUrl, const QString &qualityLabel,
                                       const QString &container, const QString &captionUrl)
{
    Q_UNUSED(videoId);

    QString base = title.isEmpty() ? QStringLiteral("youtube_video") : sanitizeFileName(title);
    const QString headers = QStringLiteral(
        "Referer: https://www.youtube.com/\r\n"
        "Origin: https://www.youtube.com\r\n"
        "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64)\r\n");
    DownloadItem *item = enqueue(videoUrl, base, container, qualityLabel,
                                 DownloadItem::Adaptive, durationSeconds,
                                 headers, thumbnail, author,
                                 QStringLiteral("youtube"));
    if (!item)
        return;
    item->setSecondaryUrl(audioUrl);
    item->setCaptionUrl(captionUrl);
    emit toast(tr("Added"), title, QStringLiteral("info"));
    scheduleNext();
}

void DownloadManager::onYouTubeFailed(const QString &videoId, const QString &error)
{
    Q_UNUSED(videoId);
    emit toast(tr("YouTube"), error, QStringLiteral("error"));
}

void DownloadManager::onParserResolved(const QString &serviceId, const QUrl &source,
                                       const QString &title, const QString &author,
                                       const QString &thumbnail, const QString &directUrl,
                                       const QString &mimeType, const QString &quality,
                                       const QString &container, const QString &headers,
                                       const QString &audioUrl)
{
    DownloadItem::StreamType streamType = DownloadItem::Progressive;
    const QString mime = mimeType.toLower();
    if (mime.contains(QLatin1String("mpegurl")) || container == QLatin1String("m3u8"))
        streamType = DownloadItem::Hls;
    else if (mime.contains(QLatin1String("dash")) || container == QLatin1String("mpd"))
        streamType = DownloadItem::Dash;

    QString base = title;
    if (base.isEmpty()) base = source.fileName();
    if (base.isEmpty()) base = QStringLiteral("media");

    if (!mime.contains(QLatin1String("mpegurl")) && !audioUrl.isEmpty())
        streamType = DownloadItem::Adaptive;

    const QString format = container.isEmpty() ? QStringLiteral("mp4") : container;
    QString effectiveHeaders = headers;
    if (effectiveHeaders.isEmpty() && serviceId == QLatin1String("soundcloud"))
        effectiveHeaders = QStringLiteral("Origin: https://soundcloud.com\r\nReferer: https://soundcloud.com/\r\n");
    DownloadItem *item = enqueue(directUrl, sanitizeFileName(base), format, quality, streamType, 0,
                                 effectiveHeaders, thumbnail, author, serviceId);
    if (!item)
        return;
    if (!audioUrl.isEmpty())
        item->setSecondaryUrl(audioUrl);
    emit toast(tr("Added"), title.isEmpty() ? base : title, QStringLiteral("info"));
    scheduleNext();
}

void DownloadManager::onParserFailed(const QString &serviceId, const QUrl &source, const QString &error)
{
    if (serviceId != QLatin1String("yt-dlp") && m_settings->ytdlpEnabled()
        && m_ytdlpParser && m_ytdlpParser->canHandle(source)) {
        emit toast(tr("Fallback"), tr("Retrying with yt-dlp…"), QStringLiteral("info"));
        m_ytdlpParser->resolve(source);
        return;
    }
    Q_UNUSED(serviceId); Q_UNUSED(source);
    emit toast(tr("Service"), error, QStringLiteral("error"));
}

void DownloadManager::onFfmpegFinished(FfmpegTask *task)
{
    recordFinishedBytes(task->item());
    emit toast(tr("Finished"), task->item()->fileName(), QStringLiteral("done"));
    m_ffmpegTasks.removeOne(task);
    task->deleteLater();
    emit itemsChanged();
    scheduleNext();
}

void DownloadManager::onFfmpegFailed(FfmpegTask *task, const QString &error)
{
    emit toast(tr("Error"), error, QStringLiteral("error"));
    m_ffmpegTasks.removeOne(task);
    task->deleteLater();
    emit itemsChanged();
    scheduleNext();
}

void DownloadManager::convert(const QString &id, const QString &format)
{
    DownloadItem *item = find(id);
    if (!item || item->state() != DownloadItem::Finished)
        return;

    const QString input = item->folder() + QStringLiteral("/") + item->fileName();
    const QFileInfo fi(input);
    const QString ext = format.toLower();
    m_pipelineInputPath = input;
    m_pipelineOutputPath = fi.absolutePath() + QStringLiteral("/")
                           + fi.completeBaseName() + QLatin1Char('.') + ext;
    m_pipelineItemId = id;
    m_embedAfterSidecar = false;

    if (ext == QLatin1String("m4a") || ext == QLatin1String("mp3")) {
        m_pipeline->transcode(input, m_pipelineOutputPath,
                              QStringLiteral("copy"), QStringLiteral("aac"), true);
    } else if (ext == QLatin1String("webm")) {
        // WebM only accepts VP8/VP9/AV1 + Vorbis/Opus, so transcode.
        m_pipeline->transcode(input, m_pipelineOutputPath,
                              QStringLiteral("libvpx"), QStringLiteral("libvorbis"));
    } else {
        // mp4 / mkv: stream copy (fast remux)
        m_pipeline->transcode(input, m_pipelineOutputPath,
                              QStringLiteral("copy"), QStringLiteral("copy"));
    }

    emit toast(tr("Converting"), fi.fileName(), QStringLiteral("info"));
}

void DownloadManager::embedSubtitles(const QString &id, const QString &subtitleUrl)
{
    DownloadItem *item = find(id);
    if (!item || item->state() != DownloadItem::Finished)
        return;

    const QString input = item->folder() + QStringLiteral("/") + item->fileName();
    const QFileInfo fi(input);
    m_pipelineInputPath = input;
    m_pipelineOutputPath = fi.absolutePath() + QStringLiteral("/")
                           + fi.completeBaseName() + "-subbed." + fi.suffix();
    m_pipelineSidecarPath = fi.absolutePath() + QStringLiteral("/")
                            + fi.completeBaseName() + ".srt";
    m_pipelineItemId = id;
    m_embedAfterSidecar = true;

    m_pipeline->downloadSidecar(subtitleUrl, m_pipelineSidecarPath);
    emit toast(tr("Subtitles"), tr("Downloading subtitles…"), QStringLiteral("info"));
}

void DownloadManager::onPipelineFinished(bool ok, const QString &error)
{
    if (m_embedAfterSidecar) {
        m_embedAfterSidecar = false;
        if (ok) {
            m_pipeline->embedSubtitles(m_pipelineInputPath, m_pipelineSidecarPath,
                                       m_pipelineOutputPath);
            return;
        }
    }
    if (ok) {
        emit toast(tr("Finished"), QFileInfo(m_pipelineOutputPath).fileName(),
                   QStringLiteral("done"));
    } else {
        emit toast(tr("Media"), error, QStringLiteral("error"));
    }
    emit itemsChanged();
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

        if (item->streamType() == DownloadItem::Progressive) {
            auto *task = createTask(item);
            m_tasks.append(task);
            ++running;
            task->start();
        } else {
            QStringList inputs;
            inputs << item->url();
            if (!item->secondaryUrl().isEmpty())
                inputs << item->secondaryUrl();
            auto *ffmpeg = new FfmpegTask(item, inputs, item->streamType() == DownloadItem::Dash,
                                          m_nam, item->serviceId() == QLatin1String("youtube"),
                                          this);
            m_ffmpegTasks.append(ffmpeg);
            ++running;
            connect(ffmpeg, &FfmpegTask::finished, this, &DownloadManager::onFfmpegFinished);
            connect(ffmpeg, &FfmpegTask::failed, this, &DownloadManager::onFfmpegFailed);
            connect(ffmpeg, &FfmpegTask::progress, this, [this, item]() { emit itemChanged(item); });
            ffmpeg->start();
        }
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

void DownloadManager::openFile(const QString &id)
{
    DownloadItem *item = find(id);
    if (!item) return;
    const QString path = item->folder() + QStringLiteral("/") + item->fileName();
    if (QFile::exists(path))
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    else
        emit toast(tr("Missing file"), tr("The file no longer exists on disk."), QStringLiteral("error"));
}

void DownloadManager::openDownloadFolder()
{
    const QString folder = m_settings->downloadFolder();
    QDir().mkpath(folder);
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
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
    recordFinishedBytes(task->item());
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

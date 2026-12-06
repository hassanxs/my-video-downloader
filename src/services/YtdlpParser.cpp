#include "YtdlpParser.h"
#include "core/Settings.h"
#include "core/YtdlpProvisioner.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QProcess>
#include <QTimer>

YtdlpParser::YtdlpParser(Settings *settings, YtdlpProvisioner *provisioner,
                         QNetworkAccessManager *nam, QObject *parent)
    : ServiceParser(parent)
    , m_settings(settings)
    , m_provisioner(provisioner)
    , m_nam(nam)
{
}

bool YtdlpParser::canHandle(const QUrl &url) const
{
    Q_UNUSED(url)
    if (!m_settings || !m_settings->ytdlpEnabled())
        return false;
    return m_provisioner && !m_provisioner->binary().isEmpty();
}

void YtdlpParser::resolve(const QUrl &url)
{
    m_source = url;
    const QString binary = m_provisioner->binary();
    if (binary.isEmpty()) {
        emit failed(serviceId(), url, tr("yt-dlp is not installed"));
        return;
    }

    m_proc = new QProcess(this);
    m_proc->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &YtdlpParser::onFinished);

    QStringList args = {
        QStringLiteral("--no-warnings"),
        QStringLiteral("--ignore-config"),
        QStringLiteral("--no-playlist"),
        QStringLiteral("--no-progress"),
        QStringLiteral("-J")
    };

    // Child process: route through the configured proxy explicitly.
    if (m_settings->proxyType() != QLatin1String("none") && !m_settings->proxyHost().isEmpty()) {
        const QString scheme = m_settings->proxyType(); // "http" or "socks5"
        QString proxy = scheme + QStringLiteral("://");
        if (!m_settings->proxyUser().isEmpty())
            proxy += m_settings->proxyUser() + QLatin1Char(':') + m_settings->proxyPassword()
                     + QLatin1Char('@');
        proxy += m_settings->proxyHost() + QLatin1Char(':') + QString::number(m_settings->proxyPort());
        args << QStringLiteral("--proxy") << proxy;
    }

    args << url.toString();
    m_proc->start(binary, args);

    // Hard timeout: hard sites can hang on bot checks.
    QTimer::singleShot(120000, this, [this]() {
        if (m_proc && m_proc->state() != QProcess::NotRunning) {
            m_proc->kill();
            emit failed(serviceId(), m_source, tr("yt-dlp timed out"));
        }
    });
}

void YtdlpParser::onFinished(int exitCode, QProcess::ExitStatus status)
{
    auto *proc = qobject_cast<QProcess *>(sender());
    if (!proc)
        return;

    const QByteArray stdoutData = proc->readAllStandardOutput();
    const QString stderrText = QString::fromUtf8(proc->readAllStandardError());
    proc->deleteLater();
    if (m_proc == proc)
        m_proc = nullptr;

    if (status == QProcess::CrashExit || exitCode != 0) {
        emit failed(serviceId(), m_source,
                    stderrText.trimmed().isEmpty()
                        ? tr("yt-dlp failed (%1)").arg(exitCode)
                        : stderrText.trimmed().left(200));
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(stdoutData);
    if (!doc.isObject()) {
        emit failed(serviceId(), m_source, tr("yt-dlp returned no usable data"));
        return;
    }
    const QJsonObject o = doc.object();

    const QString title = o.value(QStringLiteral("title")).toString();
    const QString author = o.value(QStringLiteral("uploader")).toString();
    const QString thumbnail = o.value(QStringLiteral("thumbnail")).toString();
    const QJsonArray formats = o.value(QStringLiteral("formats")).toArray();
    if (formats.isEmpty()) {
        emit failed(serviceId(), m_source, tr("yt-dlp found no formats"));
        return;
    }

    struct Pick { QJsonObject obj; int score = -1; bool muxed = false; };
    Pick bestMuxed, bestVideo, bestAudio;
    for (const QJsonValue &v : formats) {
        const QJsonObject f = v.toObject();
        const QString vcodec = f.value(QStringLiteral("vcodec")).toString();
        const QString acodec = f.value(QStringLiteral("acodec")).toString();
        const bool hasVideo = !vcodec.isEmpty() && vcodec != QLatin1String("none");
        const bool hasAudio = !acodec.isEmpty() && acodec != QLatin1String("none");
        const QString url = f.value(QStringLiteral("url")).toString();
        if (url.isEmpty())
            continue;
        const int height = f.value(QStringLiteral("height")).toInt();
        const int bitrate = f.value(QStringLiteral("bitrate")).toInt()
                            + f.value(QStringLiteral("abr")).toInt()
                            + f.value(QStringLiteral("tbr")).toInt();
        const int score = height * 100000 + bitrate;
        if (hasVideo && hasAudio && score > bestMuxed.score) {
            bestMuxed = { f, score, true };
        } else if (hasVideo && !hasAudio && score > bestVideo.score) {
            bestVideo = { f, score, false };
        } else if (!hasVideo && hasAudio && score > bestAudio.score) {
            bestAudio = { f, score, false };
        }
    }

    Pick chosen = bestMuxed.obj.isEmpty() ? bestVideo : bestMuxed;
    if (chosen.obj.isEmpty()) {
        emit failed(serviceId(), m_source, tr("yt-dlp found no video format"));
        return;
    }

    QString directUrl = chosen.obj.value(QStringLiteral("url")).toString();
    if (directUrl.isEmpty())
        directUrl = chosen.obj.value(QStringLiteral("manifest_url")).toString();
    if (directUrl.isEmpty()) {
        emit failed(serviceId(), m_source, tr("yt-dlp produced no direct URL"));
        return;
    }

    QString audioUrl;
    if (!bestMuxed.obj.isEmpty() && !bestAudio.obj.isEmpty())
        audioUrl = bestAudio.obj.value(QStringLiteral("url")).toString();

    const QString ext = chosen.obj.value(QStringLiteral("ext")).toString();
    const int height = chosen.obj.value(QStringLiteral("height")).toInt();
    const QString quality = height > 0 ? QStringLiteral("%1p").arg(height) : QString();
    const bool hls = ext == QLatin1String("m3u8") || directUrl.contains(QLatin1String(".m3u8"));

    emit resolved(serviceId(), m_source, title, author, thumbnail, directUrl,
                  hls ? QStringLiteral("application/x-mpegURL") : QStringLiteral("video/mp4"),
                  quality, ext.isEmpty() ? QStringLiteral("mp4") : ext,
                  QString(), audioUrl);
}

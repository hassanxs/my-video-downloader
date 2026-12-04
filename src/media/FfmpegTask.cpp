#include "FfmpegTask.h"
#include "core/DownloadItem.h"

#include <QProcess>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QRegularExpression>

FfmpegTask::FfmpegTask(DownloadItem *item, const QStringList &inputUrls, bool dash, QObject *parent)
    : QObject(parent)
    , m_item(item)
    , m_inputs(inputUrls)
    , m_dash(dash)
{
}

QString FfmpegTask::ffmpegBinary()
{
    QSettings s;
    const QString configured = s.value(QStringLiteral("ffmpegPath")).toString();
    if (!configured.isEmpty() && QFileInfo::exists(configured))
        return configured;

    QString found = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    if (!found.isEmpty())
        return found;

    // Common bundled locations
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        appDir + QStringLiteral("/ffmpeg.exe"),
        appDir + QStringLiteral("/ffmpeg"),
        appDir + QStringLiteral("/../bin/ffmpeg.exe"),
    };
    for (const QString &c : candidates) {
        if (QFileInfo::exists(c))
            return c;
    }
    return QString();
}

void FfmpegTask::start()
{
    const QString ffmpeg = ffmpegBinary();
    if (ffmpeg.isEmpty()) {
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(tr("ffmpeg not found"));
        emit failed(this, tr("ffmpeg not found"));
        return;
    }

    QString output = m_item->folder() + QStringLiteral("/") + m_item->fileName();
    if (QFileInfo(output).suffix().isEmpty())
        output += QStringLiteral(".mp4");

    m_item->setState(DownloadItem::Downloading);

    m_proc = new QProcess(this);
    m_proc->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &FfmpegTask::onReadyReadStandardOutput);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &FfmpegTask::onFinished);

    QStringList args;
    args << QStringLiteral("-hide_banner")
         << QStringLiteral("-loglevel") << QStringLiteral("error")
         << QStringLiteral("-nostats")
         << QStringLiteral("-progress") << QStringLiteral("pipe:1");
    if (!m_item->headers().isEmpty())
        args << QStringLiteral("-headers") << m_item->headers();
    for (const QString &input : m_inputs)
        args << QStringLiteral("-i") << input;
    args << QStringLiteral("-c") << QStringLiteral("copy")
         << QStringLiteral("-bsf:a") << QStringLiteral("aac_adtstoasc")
         << QStringLiteral("-y") << output;
    if (m_dash)
        args << QStringLiteral("-f") << QStringLiteral("mp4");

    m_proc->start(ffmpeg, args);
}

void FfmpegTask::cancel()
{
    m_cancelled = true;
    if (m_proc && m_proc->state() != QProcess::NotRunning)
        m_proc->kill();
    m_item->setState(DownloadItem::Canceled);
}

void FfmpegTask::onReadyReadStandardOutput()
{
    const QString text = QString::fromUtf8(m_proc->readAllStandardOutput());
    static const QRegularExpression re(QStringLiteral("out_time_ms=(\\d+)"));
    const auto m = re.match(text);
    if (m.hasMatch()) {
        const qint64 ms = m.captured(1).toLongLong();
        const qint64 durationMs = m_item->durationSeconds() * 1000;
        if (durationMs > 0)
            m_item->setProgressPercent(double(ms) / double(durationMs) * 100.0);
        emit progress(this);
    }
}

void FfmpegTask::onFinished(int code, QProcess::ExitStatus status)
{
    if (m_cancelled)
        return;

    if (status == QProcess::CrashExit) {
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(tr("ffmpeg crashed"));
        emit failed(this, tr("ffmpeg crashed"));
        return;
    }

    if (code != 0) {
        const QString err = QString::fromUtf8(m_proc->readAllStandardError());
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(err.isEmpty() ? tr("ffmpeg failed (%1)").arg(code) : err);
        emit failed(this, m_item->errorMessage());
        return;
    }

    m_item->setState(DownloadItem::Finished);
    emit finished(this);
}

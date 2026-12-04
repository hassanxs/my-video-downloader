#include "MediaPipeline.h"

#include <QProcess>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QFile>
#include <QCoreApplication>
#include <QRegularExpression>

MediaPipeline::MediaPipeline(QObject *parent)
    : QObject(parent)
{
}

QString MediaPipeline::ffmpegBinary()
{
    QSettings s;
    const QString configured = s.value(QStringLiteral("ffmpegPath")).toString();
    if (!configured.isEmpty() && QFileInfo::exists(configured))
        return configured;

    QString found = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    if (!found.isEmpty())
        return found;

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

void MediaPipeline::transcode(const QString &input, const QString &output,
                              const QString &videoCodec, const QString &audioCodec, bool audioOnly)
{
    QStringList args;
    args << QStringLiteral("-hide_banner") << QStringLiteral("-loglevel") << QStringLiteral("error")
         << QStringLiteral("-nostats") << QStringLiteral("-progress") << QStringLiteral("pipe:1")
         << QStringLiteral("-i") << input;
    if (audioOnly)
        args << QStringLiteral("-vn");
    args << QStringLiteral("-c:v") << (audioOnly ? QStringLiteral("copy") : videoCodec)
         << QStringLiteral("-c:a") << audioCodec
         << QStringLiteral("-y") << output;
    run(args);
}

void MediaPipeline::embedSubtitles(const QString &input, const QString &subtitleFile, const QString &output)
{
    // ffmpeg needs the subtitle path escaped for the filter syntax.
    const QString escaped = QString(subtitleFile).replace(QLatin1String(":"), QLatin1String("\\:"))
                                              .replace(QLatin1String("'"), QLatin1String("\\'"));
    QStringList args;
    args << QStringLiteral("-hide_banner") << QStringLiteral("-loglevel") << QStringLiteral("error")
         << QStringLiteral("-nostats") << QStringLiteral("-progress") << QStringLiteral("pipe:1")
         << QStringLiteral("-i") << input
         << QStringLiteral("-vf") << QStringLiteral("subtitles='%1'").arg(escaped)
         << QStringLiteral("-c:a") << QStringLiteral("copy")
         << QStringLiteral("-y") << output;
    run(args);
}

void MediaPipeline::merge(const QStringList &inputs, const QString &output)
{
    QStringList args;
    args << QStringLiteral("-hide_banner") << QStringLiteral("-loglevel") << QStringLiteral("error")
         << QStringLiteral("-nostats") << QStringLiteral("-progress") << QStringLiteral("pipe:1");
    for (const QString &in : inputs)
        args << QStringLiteral("-i") << in;
    args << QStringLiteral("-c") << QStringLiteral("copy")
         << QStringLiteral("-y") << output;
    run(args);
}

void MediaPipeline::downloadSidecar(const QString &url, const QString &outputPath)
{
    auto *nam = new QNetworkAccessManager(this);
    auto request = QNetworkRequest(QUrl(url));
    request.setRawHeader("User-Agent", "Mozilla/5.0");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = nam->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, nam, outputPath]() {
        if (reply->error() != QNetworkReply::NoError) {
            emit finished(false, reply->errorString());
        } else {
            QDir().mkpath(QFileInfo(outputPath).absolutePath());
            QFile f(outputPath);
            if (f.open(QIODevice::WriteOnly)) {
                f.write(reply->readAll());
                f.close();
                emit finished(true, QString());
            } else {
                emit finished(false, tr("Cannot write sidecar file"));
            }
        }
        reply->deleteLater();
        nam->deleteLater();
    });
}

void MediaPipeline::run(const QStringList &args, qint64 durationSeconds)
{
    const QString ffmpeg = ffmpegBinary();
    if (ffmpeg.isEmpty()) {
        emit finished(false, tr("ffmpeg not found"));
        return;
    }
    m_durationSeconds = durationSeconds;
    m_cancelled = false;
    m_proc = new QProcess(this);
    m_proc->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &MediaPipeline::onReadyReadStandardOutput);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &MediaPipeline::onFinished);
    m_proc->start(ffmpeg, args);
}

void MediaPipeline::cancel()
{
    m_cancelled = true;
    if (m_proc && m_proc->state() != QProcess::NotRunning)
        m_proc->kill();
}

void MediaPipeline::onReadyReadStandardOutput()
{
    const QString text = QString::fromUtf8(m_proc->readAllStandardOutput());
    if (m_durationSeconds > 0) {
        const QString pct = timeToPercent(text, m_durationSeconds);
        if (!pct.isEmpty())
            emit progressPercent(pct.toDouble());
    }
}

QString MediaPipeline::timeToPercent(const QString &progressText, qint64 durationSeconds) const
{
    static const QRegularExpression re(QStringLiteral("out_time_ms=(\\d+)"));
    const auto m = re.match(progressText);
    if (!m.hasMatch())
        return QString();
    const qint64 ms = m.captured(1).toLongLong();
    const qint64 totalMs = durationSeconds * 1000;
    if (totalMs <= 0)
        return QString();
    return QString::number(double(ms) / double(totalMs) * 100.0, 'f', 1);
}

void MediaPipeline::onFinished(int code, QProcess::ExitStatus status)
{
    if (m_cancelled) {
        emit finished(false, tr("Cancelled"));
        return;
    }
    if (status == QProcess::CrashExit) {
        emit finished(false, tr("ffmpeg crashed"));
        return;
    }
    if (code != 0) {
        const QString err = QString::fromUtf8(m_proc->readAllStandardError());
        emit finished(false, err.isEmpty() ? tr("ffmpeg failed (%1)").arg(code) : err);
        return;
    }
    emit finished(true, QString());
}

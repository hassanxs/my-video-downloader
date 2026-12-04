#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QProcess>

class QProcess;

// Post-download media operations driven by the sidecar ffmpeg binary:
// remux/transcode, subtitle embedding and multi-input merge.
class MediaPipeline : public QObject
{
    Q_OBJECT
public:
    explicit MediaPipeline(QObject *parent = nullptr);

    static QString ffmpegBinary();

    // Remux or transcode. videoCodec/audioCodec "copy" = stream copy.
    void transcode(const QString &input, const QString &output,
                   const QString &videoCodec, const QString &audioCodec,
                   bool audioOnly = false);
    // Embed a subtitle file (srt/ass/vtt) into the media.
    void embedSubtitles(const QString &input, const QString &subtitleFile, const QString &output);
    // Merge several inputs (e.g. video-only + audio-only).
    void merge(const QStringList &inputs, const QString &output);
    // Download a small sidecar file (e.g. a subtitle) to disk.
    void downloadSidecar(const QString &url, const QString &outputPath);

    void cancel();

signals:
    void finished(bool ok, const QString &error);
    void progressPercent(double percent);

private slots:
    void onFinished(int code, QProcess::ExitStatus status);
    void onReadyReadStandardOutput();

private:
    void run(const QStringList &args, qint64 durationSeconds = 0);
    QString timeToPercent(const QString &progressText, qint64 durationSeconds) const;
    QProcess *m_proc = nullptr;
    qint64 m_durationSeconds = 0;
    bool m_cancelled = false;
};

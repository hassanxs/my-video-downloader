#pragma once

#include <QObject>
#include <QString>
#include <QProcess>

class DownloadItem;
class QProcess;

// Downloads an HLS/DASH stream by driving a sidecar ffmpeg binary.
class FfmpegTask : public QObject
{
    Q_OBJECT
public:
    FfmpegTask(DownloadItem *item, const QStringList &inputUrls, bool dash, QObject *parent = nullptr);

    void start();
    void cancel();
    DownloadItem *item() const { return m_item; }

signals:
    void finished(FfmpegTask *task);
    void failed(FfmpegTask *task, const QString &error);
    void progress(FfmpegTask *task);

private slots:
    void onFinished(int code, QProcess::ExitStatus status);
    void onReadyReadStandardOutput();

private:
    static QString ffmpegBinary();

    DownloadItem *m_item = nullptr;
    QStringList m_inputs;
    bool m_dash = false;
    QProcess *m_proc = nullptr;
    bool m_cancelled = false;
};

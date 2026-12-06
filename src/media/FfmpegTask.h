#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QProcess>

class DownloadItem;
class QNetworkAccessManager;

// One adaptive/HLS/DASH media assembly driven by the sidecar ffmpeg binary.
// Remote stream URLs are handed to ffmpeg directly first; if that fails (for
// example googlevideo rejects an IPv6 connection because the token is bound to
// the IPv4 address), the inputs are staged locally via QNetworkAccessManager
// and the merge runs again against the local files.
class FfmpegTask : public QObject
{
    Q_OBJECT
public:
    FfmpegTask(DownloadItem *item, const QStringList &inputUrls, bool dash,
               QNetworkAccessManager *nam, bool preferLocal = false,
               QObject *parent = nullptr);

    void start();
    void cancel();

    DownloadItem *item() const { return m_item; }

signals:
    void finished(FfmpegTask *task);
    void failed(FfmpegTask *task, const QString &error);
    void progress(FfmpegTask *task);

private slots:
    void onReadyReadStandardOutput();
    void onFinished(int code, QProcess::ExitStatus status);

private:
    void runFfmpeg(const QStringList &inputs);
    bool beginStaging();
    static QString ffmpegBinary();
    QString stageInput(const QString &url, int index);
    void cleanupStaged();
    QString outputPath() const;

    DownloadItem *m_item = nullptr;
    QStringList m_inputs;
    bool m_dash = false;
    QNetworkAccessManager *m_nam = nullptr;
    QProcess *m_proc = nullptr;
    bool m_cancelled = false;
    bool m_retriedLocal = false;
    bool m_preferLocal = false;
    QStringList m_stagedFiles;
};

#pragma once

#include <QObject>
#include <QString>
#include <qfile.h>
#include <QNetworkReply>

class DownloadItem;
class QNetworkAccessManager;

// One active HTTP download. Writes to <file>.part and renames on completion.
// Supports pause/resume via HTTP Range requests.
class DownloadTask : public QObject
{
    Q_OBJECT
public:
    DownloadTask(DownloadItem *item, QNetworkAccessManager *nam, QObject *parent = nullptr);
    ~DownloadTask() override;

    DownloadItem *item() const { return m_item; }
    QString partFilePath() const;

    void start();
    void pause();
    void resume();
    void cancel();

signals:
    void finished(DownloadTask *task);
    void failed(DownloadTask *task, const QString &error);
    void progress(DownloadTask *task);

private slots:
    void onReadyRead();
    void onDownloadProgress(qint64 received, qint64 total);
    void onFinished();
    void onError(QNetworkReply::NetworkError code);

private:
    void closeFile();
    void finishSuccessfully();

    DownloadItem *m_item = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_reply = nullptr;
    QFile m_file;
    qint64 m_resumeOffset = 0;
    qint64 m_speedWindowBytes = 0;
    qint64 m_speedWindowStart = 0;
    bool m_cancelling = false;
};

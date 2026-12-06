#include "DownloadTask.h"
#include "DownloadItem.h"

#include <QDir>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QElapsedTimer>

DownloadTask::DownloadTask(DownloadItem *item, QNetworkAccessManager *nam, QObject *parent)
    : QObject(parent)
    , m_item(item)
    , m_nam(nam)
{
}

DownloadTask::~DownloadTask()
{
    closeFile();
    if (m_reply) {
        m_reply->abort();
        m_reply->deleteLater();
    }
}

QString DownloadTask::partFilePath() const
{
    return m_item->fileName().isEmpty()
        ? QString()
        : m_item->folder() + QStringLiteral("/") + m_item->fileName() + QStringLiteral(".part");
}

void DownloadTask::start()
{
    if (m_item->fileName().isEmpty() || m_item->folder().isEmpty()) {
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(tr("Missing folder or file name"));
        emit failed(this, m_item->errorMessage());
        return;
    }

    QDir().mkpath(m_item->folder());

    const QString part = partFilePath();
    m_resumeOffset = 0;
    if (QFile::exists(part)) {
        m_resumeOffset = QFileInfo(part).size();
    }

    m_file.setFileName(part);
    const QIODevice::OpenMode mode = m_resumeOffset > 0
        ? (QIODevice::WriteOnly | QIODevice::Append)
        : (QIODevice::WriteOnly | QIODevice::Truncate);
    if (!m_file.open(mode)) {
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(tr("Cannot open file: %1").arg(m_file.errorString()));
        emit failed(this, m_item->errorMessage());
        return;
    }

    QNetworkRequest request(QUrl(m_item->url()));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    // Optional per-item headers (e.g. YouTube referer required by googlevideo).
    const QString rawHeaders = m_item->headers();
    if (!rawHeaders.isEmpty()) {
        const QStringList lines = rawHeaders.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (QString line : lines) {
            const int colon = line.indexOf(QLatin1Char(':'));
            if (colon > 0)
                request.setRawHeader(line.left(colon).trimmed().toUtf8(),
                                     line.mid(colon + 1).trimmed().toUtf8());
        }
    }
    if (m_resumeOffset > 0)
        request.setRawHeader("Range", "bytes=" + QByteArray::number(m_resumeOffset) + '-');
    else
        request.setRawHeader("Range", "bytes=0-");

    m_item->setState(DownloadItem::Downloading);
    m_reply = m_nam->get(request);
    connect(m_reply, &QNetworkReply::readyRead, this, &DownloadTask::onReadyRead);
    connect(m_reply, &QNetworkReply::downloadProgress,
            this, &DownloadTask::onDownloadProgress);
    connect(m_reply, &QNetworkReply::finished, this, &DownloadTask::onFinished);
    connect(m_reply, &QNetworkReply::errorOccurred, this, &DownloadTask::onError);
}

void DownloadTask::pause()
{
    if (m_reply) {
        m_cancelling = false;
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    closeFile();
    m_item->setState(DownloadItem::Paused);
}

void DownloadTask::resume()
{
    if (m_item->state() == DownloadItem::Paused || m_item->state() == DownloadItem::Error)
        start();
}

void DownloadTask::cancel()
{
    m_cancelling = true;
    if (m_reply) {
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    closeFile();
    const QString part = partFilePath();
    if (QFile::exists(part))
        QFile::remove(part);
    m_item->setState(DownloadItem::Canceled);
}

void DownloadTask::closeFile()
{
    if (m_file.isOpen())
        m_file.close();
}

void DownloadTask::onReadyRead()
{
    if (!m_reply || !m_file.isOpen())
        return;
    const QByteArray data = m_reply->readAll();
    if (!data.isEmpty())
        m_file.write(data);
    m_file.flush();
}

void DownloadTask::onDownloadProgress(qint64 received, qint64 total)
{
    // `received`/`total` are relative to the request; add resume offset.
    m_item->setBytesReceived(m_resumeOffset + received);
    if (total > 0)
        m_item->setBytesTotal(m_resumeOffset + total);

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_speedWindowStart == 0)
        m_speedWindowStart = now;
    m_speedWindowBytes += received;
    const qint64 elapsed = now - m_speedWindowStart;
    if (elapsed >= 1000) {
        m_item->setSpeed(qint64(double(m_speedWindowBytes) * 1000.0 / double(elapsed)));
        m_speedWindowBytes = 0;
        m_speedWindowStart = now;
    }
    emit progress(this);
}

void DownloadTask::onFinished()
{
    if (!m_reply)
        return;

    if (m_reply->error() != QNetworkReply::NoError) {
        const QString err = m_reply->errorString();
        closeFile();
        m_reply->deleteLater();
        m_reply = nullptr;
        if (!m_cancelling) {
            m_item->setState(DownloadItem::Error);
            m_item->setErrorMessage(err);
            emit failed(this, err);
        }
        return;
    }

    const QByteArray data = m_reply->readAll();
    if (m_file.isOpen() && !data.isEmpty()) {
        m_file.write(data);
        m_file.flush();
    }
    closeFile();
    m_reply->deleteLater();
    m_reply = nullptr;

    finishSuccessfully();
}

void DownloadTask::onError(QNetworkReply::NetworkError)
{
    // Handled in onFinished(); kept for clarity.
}

void DownloadTask::finishSuccessfully()
{
    const QString part = partFilePath();
    const QString finalPath = part;
    if (!finalPath.isEmpty() && QFile::exists(part)) {
        const QString target = part; // placeholder; rename below
        Q_UNUSED(target);
    }
    // Rename .part -> final file name.
    const QString finalName = m_item->folder() + QStringLiteral("/") + m_item->fileName();
    if (QFile::exists(finalName))
        QFile::remove(finalName);
    if (!QFile::rename(part, finalName)) {
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(tr("Cannot finalize file"));
        emit failed(this, m_item->errorMessage());
        return;
    }
    // Ensure usage stats/detail reflect the real file even when the server did
    // not send Content-Length (otherwise bytesReceived stays 0 for finished items).
    const qint64 finalSize = QFileInfo(finalName).size();
    if (finalSize > 0 && (m_item->bytesTotal() <= 0 || m_item->bytesReceived() < finalSize)) {
        m_item->setBytesTotal(finalSize);
        m_item->setBytesReceived(finalSize);
    } else {
        m_item->setBytesReceived(m_item->bytesTotal());
    }
    m_item->setSpeed(0);
    m_item->setState(DownloadItem::Finished);
    emit finished(this);
}

#include "YtdlpProvisioner.h"
#include "Settings.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QFileDevice>

QString YtdlpProvisioner::version()
{
    return QStringLiteral("2026.11.23");
}

QString YtdlpProvisioner::downloadUrl()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("https://github.com/yt-dlp/yt-dlp/releases/download/2026.11.23/yt-dlp.exe");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("https://github.com/yt-dlp/yt-dlp/releases/download/2026.11.23/yt-dlp_macos");
#else
    return QStringLiteral("https://github.com/yt-dlp/yt-dlp/releases/download/2026.11.23/yt-dlp");
#endif
}

QString YtdlpProvisioner::sha256()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("622ed48023cac1daa52a3bf3a6ac38f03514de214b5f0fa069389fd0f6d17e5c");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("57654854886d0398a798895aadf5173e2749fbb5e249b9f3728022ab376e11fb");
#else
    return QStringLiteral("e8665ed64d6b9172773e812f891fb707a0cb1ee8d9ef4fc1acb00cabee4c5256");
#endif
}

QString YtdlpProvisioner::binary() const
{
    const QString configured = m_settings ? m_settings->ytdlpPath() : QString();
    if (!configured.isEmpty() && QFileInfo::exists(configured))
        return configured;

    const QStringList names = {
#if defined(Q_OS_WIN)
        QStringLiteral("yt-dlp.exe")
#else
        QStringLiteral("yt-dlp")
#endif
    };
    for (const QString &n : names) {
        const QString found = QStandardPaths::findExecutable(n);
        if (!found.isEmpty())
            return found;
    }

    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        installDir() + QStringLiteral("/") + names.first(),
        appDir + QStringLiteral("/") + names.first()
    };
    for (const QString &c : candidates) {
        if (QFileInfo::exists(c))
            return c;
    }
    return QString();
}

YtdlpProvisioner::YtdlpProvisioner(Settings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_nam(new QNetworkAccessManager(this))
{
    setStatus(tr("Checking yt-dlp…"));
}

QString YtdlpProvisioner::installDir() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/ytdlp");
}

void YtdlpProvisioner::setStatus(const QString &text)
{
    if (m_statusText == text) return;
    m_statusText = text;
    emit statusTextChanged();
}

void YtdlpProvisioner::downloadAndInstall()
{
    if (m_busy) return;

    m_busy = true;
    m_progress = 0.0;
    emit busyChanged();
    emit progressChanged();

#if defined(Q_OS_WIN)
    const QString exeName = QStringLiteral("yt-dlp.exe");
#else
    const QString exeName = QStringLiteral("yt-dlp");
#endif
    const QString path = installDir() + QStringLiteral("/") + exeName;
    QDir().mkpath(installDir());

    // Resume if the pinned binary is already downloaded and valid.
    if (QFileInfo::exists(path)) {
        QCryptographicHash hash(QCryptographicHash::Sha256);
        QFile reader(path);
        if (reader.open(QIODevice::ReadOnly)) {
            hash.addData(&reader);
            reader.close();
            if (QString::fromLatin1(hash.result().toHex()) == sha256()) {
                m_settings->setYtdlpPath(path);
                setStatus(tr("yt-dlp %1 ready").arg(version()));
                m_busy = false;
                emit busyChanged();
                emit availableChanged();
                emit finished(true, path, QString());
                return;
            }
        }
        QFile::remove(path);
    }

    m_file = new QFile(path, this);
    if (!m_file->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setStatus(tr("Cannot write download file"));
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), tr("Cannot write download file"));
        return;
    }

    QNetworkRequest request{QUrl(downloadUrl())};
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("MyVideoDownloader/%1").arg(QCoreApplication::applicationVersion()));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    m_reply = m_nam->get(request);
    connect(m_reply, &QNetworkReply::readyRead, this, &YtdlpProvisioner::onReadyRead);
    connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        m_total = total > 0 ? total : m_total;
        if (m_total > 0) {
            m_progress = double(received) / double(m_total);
            emit progressChanged();
        }
    });
    connect(m_reply, &QNetworkReply::finished, this, &YtdlpProvisioner::onFinished);

    setStatus(tr("Downloading yt-dlp %1…").arg(version()));
}

void YtdlpProvisioner::cancel()
{
    if (m_reply) {
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    setStatus(tr("Cancelled"));
    m_busy = false;
    emit busyChanged();
}

void YtdlpProvisioner::onReadyRead()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply || !m_file)
        return;
    const QByteArray data = reply->readAll();
    if (!data.isEmpty())
        m_file->write(data);
}

void YtdlpProvisioner::onFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    const QString error = reply->error() == QNetworkReply::NoError
                          ? QString() : reply->errorString();
    reply->deleteLater();
    if (m_reply == reply)
        m_reply = nullptr;

    if (m_file) {
        m_file->flush();
        m_file->close();
    }

    if (!error.isEmpty()) {
        setStatus(tr("Download failed: %1").arg(error));
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), error);
        return;
    }

    const QString path = m_file->fileName();
    QCryptographicHash hash(QCryptographicHash::Sha256);
    QFile reader(path);
    if (!reader.open(QIODevice::ReadOnly)) {
        setStatus(tr("Cannot verify download"));
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), tr("Cannot verify download"));
        return;
    }
    hash.addData(&reader);
    reader.close();
    if (QString::fromLatin1(hash.result().toHex()) != sha256()) {
        setStatus(tr("Checksum mismatch — download discarded"));
        QFile::remove(path);
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), tr("Checksum mismatch"));
        return;
    }

#if !defined(Q_OS_WIN)
    // Make the static build executable on Unix-like platforms.
    QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                | QFileDevice::ExeOwner | QFileDevice::ReadGroup
                                | QFileDevice::ExeGroup | QFileDevice::ReadOther
                                | QFileDevice::ExeOther);
#endif

    m_settings->setYtdlpPath(path);
    setStatus(tr("yt-dlp %1 ready").arg(version()));
    m_busy = false;
    emit busyChanged();
    emit availableChanged();
    emit finished(true, path, QString());
}

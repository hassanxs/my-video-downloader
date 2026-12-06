#include "FfmpegProvisioner.h"
#include "Settings.h"
#include "media/MediaPipeline.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>

FfmpegProvisioner::FfmpegProvisioner(Settings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_nam(new QNetworkAccessManager(this))
{
    setStatus(tr("Checking ffmpeg…"));
}

QString FfmpegProvisioner::downloadUrl()
{
    return QStringLiteral("https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip");
}

QString FfmpegProvisioner::sha256()
{
    // SHA-256 of the pinned release archive (published at
    // https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip.sha256).
    return QStringLiteral("b9bbbb3acece000cbeec994f856649354e52c773807841e78908374b24d658fd");
}

QString FfmpegProvisioner::version() const
{
    return QStringLiteral("9.1");
}

bool FfmpegProvisioner::isInstalled() const
{
    return !MediaPipeline::ffmpegBinary().isEmpty();
}

void FfmpegProvisioner::setStatus(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

QString FfmpegProvisioner::installRoot() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/ffmpeg");
}

void FfmpegProvisioner::downloadAndInstall()
{
    if (m_busy)
        return;

    m_busy = true;
    m_progress = 0.0;
    m_total = 0;
    m_received = 0;
    emit busyChanged();
    emit progressChanged();

    const QString zipPath = installRoot() + QStringLiteral("/ffmpeg-%1.zip").arg(version());
    QDir().mkpath(installRoot());

    // Resume path: a previously downloaded, valid archive needs no fetch.
    if (QFileInfo::exists(zipPath)) {
        QCryptographicHash hash(QCryptographicHash::Sha256);
        QFile reader(zipPath);
        if (reader.open(QIODevice::ReadOnly)) {
            hash.addData(&reader);
            reader.close();
            if (QString::fromLatin1(hash.result().toHex()) == sha256()) {
                setStatus(tr("Verifying download…"));
                verifyAndExtract();
                return;
            }
        }
        QFile::remove(zipPath);
    }

    m_file = new QFile(zipPath, this);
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

    QNetworkReply *reply = m_nam->get(request);
    m_reply = reply;
    connect(reply, &QNetworkReply::readyRead, this, &FfmpegProvisioner::onReadyRead);
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        m_received = received;
        m_total = total > 0 ? total : m_total;
        if (m_total > 0) {
            m_progress = double(m_received) / double(m_total);
            emit progressChanged();
        }
    });
    connect(reply, &QNetworkReply::finished, this, &FfmpegProvisioner::onFinished);

    setStatus(tr("Downloading ffmpeg %1…").arg(version()));
}

void FfmpegProvisioner::cancel()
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

void FfmpegProvisioner::onReadyRead()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply || !m_file)
        return;
    const QByteArray data = reply->readAll();
    if (!data.isEmpty())
        m_file->write(data);
}

void FfmpegProvisioner::onFinished()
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

    setStatus(tr("Verifying download…"));
    verifyAndExtract();
}

void FfmpegProvisioner::verifyAndExtract()
{
    const QString zipPath = installRoot() + QStringLiteral("/ffmpeg-%1.zip").arg(version());

    QCryptographicHash hash(QCryptographicHash::Sha256);
    QFile reader(zipPath);
    if (!reader.open(QIODevice::ReadOnly)) {
        setStatus(tr("Cannot read downloaded file"));
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), tr("Cannot read downloaded file"));
        return;
    }
    hash.addData(&reader);
    reader.close();
    const QString digest = QString::fromLatin1(hash.result().toHex());
    if (digest != sha256()) {
        setStatus(tr("Checksum mismatch — download discarded"));
        QFile::remove(zipPath);
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), tr("Checksum mismatch"));
        return;
    }

    const QString dest = installRoot() + QStringLiteral("/%1").arg(version());
    QDir().mkpath(dest);

#if defined(Q_OS_WIN)
    // Prefer Windows' built-in bsdtar; fall back to PowerShell Expand-Archive.
    const QString tar = QStandardPaths::findExecutable(QStringLiteral("tar"));
    bool extracted = false;
    if (!tar.isEmpty()) {
        QProcess proc;
        proc.start(tar, {QStringLiteral("-xf"), zipPath, QStringLiteral("-C"), dest});
        extracted = proc.waitForStarted(5000) && proc.waitForFinished(600000)
                    && proc.exitCode() == 0;
    }
    if (!extracted) {
        QString powershell = QStandardPaths::findExecutable(QStringLiteral("pwsh"));
        if (powershell.isEmpty())
            powershell = QStandardPaths::findExecutable(QStringLiteral("powershell"));
        if (powershell.isEmpty()) {
            const QStringList candidates = {
                QStringLiteral("C:/Program Files/PowerShell/7/pwsh.exe"),
                QStringLiteral("C:/Windows/System32/WindowsPowerShell/v1.0/powershell.exe")
            };
            for (const QString &c : candidates) {
                if (QFileInfo::exists(c)) { powershell = c; break; }
            }
        }
        if (powershell.isEmpty()) {
            setStatus(tr("No extractor available (tar/PowerShell)"));
            m_busy = false;
            emit busyChanged();
            emit finished(false, QString(), tr("No extractor available"));
            return;
        }

        QProcess proc;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("MVD_ZIP"), zipPath);
        env.insert(QStringLiteral("MVD_DEST"), dest);
        proc.setProcessEnvironment(env);
        const QString script =
            QStringLiteral("Expand-Archive -LiteralPath $env:MVD_ZIP -DestinationPath $env:MVD_DEST -Force");
        const QByteArray encoded = QByteArray(reinterpret_cast<const char*>(script.utf16()),
                                              script.size() * 2)
                                       .toBase64();
        proc.start(powershell, {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"),
                                QStringLiteral("-EncodedCommand"), QString::fromLatin1(encoded)});
        extracted = proc.waitForStarted(5000) && proc.waitForFinished(600000)
                    && proc.exitCode() == 0;
    }

    if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
        fprintf(stderr, "FFMPEG extract ok=%d entries=%d\n", extracted ? 1 : 0,
                QDir(dest).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size());

    if (!extracted) {
        setStatus(tr("Extraction failed"));
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), tr("Extraction failed"));
        return;
    }
#else
    // macOS/Linux fallback: unzip.
    QProcess proc;
    proc.start(QStringLiteral("unzip"), {QStringLiteral("-o"), zipPath, QStringLiteral("-d"), dest});
    if (!proc.waitForStarted(5000) || !proc.waitForFinished(600000) || proc.exitCode() != 0) {
        const QByteArray err = proc.readAllStandardError();
        setStatus(tr("Extraction failed"));
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), tr("Extraction failed: %1").arg(
                                        QString::fromUtf8(err).left(200)));
        return;
    }
    if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
        fprintf(stderr, "FFMPEG extract done dest=%s entries=%d\n", qPrintable(dest),
                QDir(dest).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size());
#endif

    // Locate ffmpeg.exe inside the extracted tree.
    QDirIterator it(dest, QStringList() << QStringLiteral("ffmpeg.exe") << QStringLiteral("ffmpeg"),
                    QDir::Files, QDirIterator::Subdirectories);
    if (!it.hasNext()) {
        setStatus(tr("ffmpeg binary not found in archive"));
        m_busy = false;
        emit busyChanged();
        emit finished(false, QString(), tr("ffmpeg not found in archive"));
        return;
    }
    const QString binary = it.next();
    m_settings->setFfmpegPath(binary);

    QFile::remove(zipPath);

    setStatus(tr("ffmpeg %1 installed").arg(version()));
    m_busy = false;
    emit busyChanged();
    emit installedChanged();
    emit finished(true, binary, QString());
}

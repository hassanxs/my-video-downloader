#pragma once

#include <QObject>
#include <QString>

class Settings;
class QNetworkAccessManager;
class QNetworkReply;
class QFile;

// Detects a usable ffmpeg and, when none exists, downloads a pinned static
// build into the user's application data folder and points Settings at it.
class FfmpegProvisioner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool installed READ isInstalled NOTIFY installedChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString ffmpegVersion READ version CONSTANT)
public:
    explicit FfmpegProvisioner(Settings *settings, QObject *parent = nullptr);

    bool isInstalled() const;
    bool busy() const { return m_busy; }
    double progress() const { return m_progress; }
    QString statusText() const { return m_statusText; }

    // Pinned release (gyan.dev "essentials", GPL build).
    static QString downloadUrl();
    static QString sha256();
    QString version() const;

    Q_INVOKABLE void downloadAndInstall();
    Q_INVOKABLE void cancel();

signals:
    void installedChanged();
    void busyChanged();
    void progressChanged();
    void statusTextChanged();
    void finished(bool ok, const QString &path, const QString &error);

private slots:
    void onReadyRead();
    void onFinished();

private:
    void setStatus(const QString &text);
    void verifyAndExtract();
    QString installRoot() const;

    Settings *m_settings = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_reply = nullptr;
    QFile *m_file = nullptr;
    qint64 m_total = 0;
    qint64 m_received = 0;
    bool m_busy = false;
    double m_progress = 0.0;
    QString m_statusText;
};

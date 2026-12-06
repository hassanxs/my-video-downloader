#pragma once

#include <QObject>
#include <QString>

class Settings;
class QNetworkAccessManager;
class QNetworkReply;
class QFile;

// Detects or downloads a pinned static yt-dlp build used by the optional
// fallback resolver for hard-to-parse sites.
class YtdlpProvisioner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString ytdlpVersion READ version CONSTANT)
public:
    explicit YtdlpProvisioner(Settings *settings, QObject *parent = nullptr);

    bool available() const { return !binary().isEmpty(); }
    bool busy() const { return m_busy; }
    double progress() const { return m_progress; }
    QString statusText() const { return m_statusText; }

    QString binary() const;
    static QString version();
    static QString downloadUrl();
    static QString sha256();

    Q_INVOKABLE void downloadAndInstall();
    Q_INVOKABLE void cancel();

signals:
    void availableChanged();
    void busyChanged();
    void progressChanged();
    void statusTextChanged();
    void finished(bool ok, const QString &path, const QString &error);

private slots:
    void onReadyRead();
    void onFinished();

private:
    void setStatus(const QString &text);
    QString installDir() const;

    Settings *m_settings = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_reply = nullptr;
    QFile *m_file = nullptr;
    qint64 m_total = 0;
    bool m_busy = false;
    double m_progress = 0.0;
    QString m_statusText;
};

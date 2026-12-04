#pragma once

#include <QObject>
#include <QString>

// Thin QSettings wrapper exposed to QML.
class Settings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString downloadFolder READ downloadFolder WRITE setDownloadFolder NOTIFY downloadFolderChanged)
    Q_PROPERTY(bool smartMode READ smartMode WRITE setSmartMode NOTIFY smartModeChanged)
    Q_PROPERTY(int maxConcurrentDownloads READ maxConcurrentDownloads WRITE setMaxConcurrentDownloads NOTIFY maxConcurrentDownloadsChanged)
    Q_PROPERTY(bool startMinimized READ startMinimized WRITE setStartMinimized NOTIFY startMinimizedChanged)
    Q_PROPERTY(bool runInBackground READ runInBackground WRITE setRunInBackground NOTIFY runInBackgroundChanged)
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(QString ffmpegPath READ ffmpegPath WRITE setFfmpegPath NOTIFY ffmpegPathChanged)

public:
    explicit Settings(QObject *parent = nullptr);

    QString downloadFolder() const { return m_downloadFolder; }
    bool smartMode() const { return m_smartMode; }
    int maxConcurrentDownloads() const { return m_maxConcurrentDownloads; }
    bool startMinimized() const { return m_startMinimized; }
    bool runInBackground() const { return m_runInBackground; }
    QString theme() const { return m_theme; }
    QString ffmpegPath() const { return m_ffmpegPath; }

    void setDownloadFolder(const QString &v);
    void setSmartMode(bool v);
    void setMaxConcurrentDownloads(int v);
    void setStartMinimized(bool v);
    void setRunInBackground(bool v);
    void setTheme(const QString &v);
    void setFfmpegPath(const QString &v);

    Q_INVOKABLE void resetDownloadFolder();

signals:
    void downloadFolderChanged();
    void ffmpegPathChanged();
    void smartModeChanged();
    void maxConcurrentDownloadsChanged();
    void startMinimizedChanged();
    void runInBackgroundChanged();
    void themeChanged();

private:
    QString m_downloadFolder;
    bool m_smartMode = false;
    int m_maxConcurrentDownloads = 3;
    bool m_startMinimized = false;
    bool m_runInBackground = false;
    QString m_theme = QStringLiteral("system");
    QString m_ffmpegPath;
};

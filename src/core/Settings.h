#pragma once

#include <QObject>
#include <QString>
#include <QDir>

class QTranslator;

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
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled NOTIFY notificationsEnabledChanged)
    Q_PROPERTY(bool notificationSound READ notificationSound WRITE setNotificationSound NOTIFY notificationSoundChanged)
    Q_PROPERTY(int speedLimitKB READ speedLimitKB WRITE setSpeedLimitKB NOTIFY speedLimitKBChanged)
    Q_PROPERTY(QString proxyType READ proxyType WRITE setProxyType NOTIFY proxyTypeChanged)
    Q_PROPERTY(QString proxyHost READ proxyHost WRITE setProxyHost NOTIFY proxyHostChanged)
    Q_PROPERTY(int proxyPort READ proxyPort WRITE setProxyPort NOTIFY proxyPortChanged)
    Q_PROPERTY(QString proxyUser READ proxyUser WRITE setProxyUser NOTIFY proxyUserChanged)
    Q_PROPERTY(QString proxyPassword READ proxyPassword WRITE setProxyPassword NOTIFY proxyPasswordChanged)
    Q_PROPERTY(bool dailyLimitEnabled READ dailyLimitEnabled WRITE setDailyLimitEnabled NOTIFY dailyLimitEnabledChanged)
    Q_PROPERTY(int dailyLimitMB READ dailyLimitMB WRITE setDailyLimitMB NOTIFY dailyLimitMBChanged)
    Q_PROPERTY(int maxItemsPerDay READ maxItemsPerDay WRITE setMaxItemsPerDay NOTIFY maxItemsPerDayChanged)
    Q_PROPERTY(QString ytdlpPath READ ytdlpPath WRITE setYtdlpPath NOTIFY ytdlpPathChanged)
    Q_PROPERTY(bool ytdlpEnabled READ ytdlpEnabled WRITE setYtdlpEnabled NOTIFY ytdlpEnabledChanged)

public:
    explicit Settings(QObject *parent = nullptr);

    QString downloadFolder() const { return m_downloadFolder; }
    bool smartMode() const { return m_smartMode; }
    int maxConcurrentDownloads() const { return m_maxConcurrentDownloads; }
    bool startMinimized() const { return m_startMinimized; }
    bool runInBackground() const { return m_runInBackground; }
    QString theme() const { return m_theme; }
    QString ffmpegPath() const { return m_ffmpegPath; }
    QString language() const { return m_language; }
    bool notificationsEnabled() const { return m_notificationsEnabled; }
    bool notificationSound() const { return m_notificationSound; }
    int speedLimitKB() const { return m_speedLimitKB; }
    QString proxyType() const { return m_proxyType; }
    QString proxyHost() const { return m_proxyHost; }
    int proxyPort() const { return m_proxyPort; }
    QString proxyUser() const { return m_proxyUser; }
    QString proxyPassword() const { return m_proxyPassword; }
    QString homeFolder() const { return QDir::homePath(); }
    bool dailyLimitEnabled() const { return m_dailyLimitEnabled; }
    int dailyLimitMB() const { return m_dailyLimitMB; }
    int maxItemsPerDay() const { return m_maxItemsPerDay; }
    QString ytdlpPath() const { return m_ytdlpPath; }
    bool ytdlpEnabled() const { return m_ytdlpEnabled; }

    void setDownloadFolder(const QString &v);
    void setSmartMode(bool v);
    void setMaxConcurrentDownloads(int v);
    void setStartMinimized(bool v);
    void setRunInBackground(bool v);
    void setTheme(const QString &v);
    void setFfmpegPath(const QString &v);
    void setLanguage(const QString &v);
    void setNotificationsEnabled(bool v);
    void setNotificationSound(bool v);
    void setSpeedLimitKB(int v);
    void setProxyType(const QString &v);
    void setProxyHost(const QString &v);
    void setProxyPort(int v);
    void setProxyUser(const QString &v);
    void setProxyPassword(const QString &v);
    void setDailyLimitEnabled(bool v);
    void setDailyLimitMB(int v);
    void setMaxItemsPerDay(int v);
    void setYtdlpPath(const QString &v);
    void setYtdlpEnabled(bool v);

    Q_INVOKABLE void resetDownloadFolder();
    void applyLanguage(const QString &lang);

signals:
    void downloadFolderChanged();
    void ffmpegPathChanged();
    void smartModeChanged();
    void maxConcurrentDownloadsChanged();
    void startMinimizedChanged();
    void runInBackgroundChanged();
    void themeChanged();
    void languageChanged();
    void notificationsEnabledChanged();
    void notificationSoundChanged();
    void speedLimitKBChanged();
    void proxyTypeChanged();
    void proxyHostChanged();
    void proxyPortChanged();
    void proxyUserChanged();
    void proxyPasswordChanged();
    void dailyLimitEnabledChanged();
    void dailyLimitMBChanged();
    void maxItemsPerDayChanged();
    void ytdlpPathChanged();
    void ytdlpEnabledChanged();

private:
    QString m_downloadFolder;
    bool m_smartMode = false;
    int m_maxConcurrentDownloads = 3;
    bool m_startMinimized = false;
    bool m_runInBackground = false;
    QString m_theme = QStringLiteral("system");
    QString m_ffmpegPath;
    QString m_language = QStringLiteral("system");
    bool m_notificationsEnabled = true;
    bool m_notificationSound = false;
    int m_speedLimitKB = 0;
    QString m_proxyType = QStringLiteral("none");
    QString m_proxyHost;
    int m_proxyPort = 0;
    QString m_proxyUser;
    QString m_proxyPassword;
    QTranslator *m_translator = nullptr;
    bool m_dailyLimitEnabled = false;
    int m_dailyLimitMB = 1024;
    int m_maxItemsPerDay = 0;
    QString m_ytdlpPath;
    bool m_ytdlpEnabled = true;
};

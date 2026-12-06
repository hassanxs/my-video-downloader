#include "Settings.h"

#include <QSettings>
#include <QStandardPaths>
#include <QDir>
#include <QUrl>
#include <QCoreApplication>
#include <QTranslator>

static QString normalizePath(const QString &value)
{
    if (value.startsWith(QStringLiteral("file://")))
        return QUrl(value).toLocalFile();
    return value;
}

Settings::Settings(QObject *parent)
    : QObject(parent)
{
    QSettings s;
    const QString defaultFolder = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation)
                                  + QStringLiteral("/My Video Downloader");
    m_downloadFolder = s.value(QStringLiteral("downloadFolder"), defaultFolder).toString();
    m_smartMode = s.value(QStringLiteral("smartMode"), false).toBool();
    m_maxConcurrentDownloads = s.value(QStringLiteral("maxConcurrentDownloads"), 3).toInt();
    m_startMinimized = s.value(QStringLiteral("startMinimized"), false).toBool();
    m_runInBackground = s.value(QStringLiteral("runInBackground"), false).toBool();
    m_theme = s.value(QStringLiteral("theme"), QStringLiteral("system")).toString();
    m_ffmpegPath = s.value(QStringLiteral("ffmpegPath")).toString();
    m_language = s.value(QStringLiteral("language"), QStringLiteral("system")).toString();
    m_notificationsEnabled = s.value(QStringLiteral("notificationsEnabled"), true).toBool();
    m_notificationSound = s.value(QStringLiteral("notificationSound"), false).toBool();
    m_speedLimitKB = s.value(QStringLiteral("speedLimitKB"), 0).toInt();
    m_proxyType = s.value(QStringLiteral("proxyType"), QStringLiteral("none")).toString();
    m_proxyHost = s.value(QStringLiteral("proxyHost")).toString();
    m_proxyPort = s.value(QStringLiteral("proxyPort"), 0).toInt();
    m_proxyUser = s.value(QStringLiteral("proxyUser")).toString();
    m_proxyPassword = s.value(QStringLiteral("proxyPassword")).toString();
    m_dailyLimitEnabled = s.value(QStringLiteral("dailyLimitEnabled"), false).toBool();
    m_dailyLimitMB = s.value(QStringLiteral("dailyLimitMB"), 1024).toInt();
    m_maxItemsPerDay = s.value(QStringLiteral("maxItemsPerDay"), 0).toInt();
    m_ytdlpPath = s.value(QStringLiteral("ytdlpPath")).toString();
    m_ytdlpEnabled = s.value(QStringLiteral("ytdlpEnabled"), true).toBool();
    applyLanguage(m_language);
}

void Settings::setDownloadFolder(const QString &v)
{
    const QString normalized = normalizePath(v);
    if (m_downloadFolder == normalized) return;
    m_downloadFolder = normalized;
    QSettings().setValue(QStringLiteral("downloadFolder"), normalized);
    emit downloadFolderChanged();
}

void Settings::setSmartMode(bool v)
{
    if (m_smartMode == v) return;
    m_smartMode = v;
    QSettings().setValue(QStringLiteral("smartMode"), v);
    emit smartModeChanged();
}

void Settings::setMaxConcurrentDownloads(int v)
{
    v = qBound(1, v, 8);
    if (m_maxConcurrentDownloads == v) return;
    m_maxConcurrentDownloads = v;
    QSettings().setValue(QStringLiteral("maxConcurrentDownloads"), v);
    emit maxConcurrentDownloadsChanged();
}

void Settings::setStartMinimized(bool v)
{
    if (m_startMinimized == v) return;
    m_startMinimized = v;
    QSettings().setValue(QStringLiteral("startMinimized"), v);
    emit startMinimizedChanged();
}

void Settings::setRunInBackground(bool v)
{
    if (m_runInBackground == v) return;
    m_runInBackground = v;
    QSettings().setValue(QStringLiteral("runInBackground"), v);
    emit runInBackgroundChanged();
}

void Settings::setTheme(const QString &v)
{
    if (m_theme == v) return;
    m_theme = v;
    QSettings().setValue(QStringLiteral("theme"), v);
    emit themeChanged();
}

void Settings::setFfmpegPath(const QString &v)
{
    const QString normalized = normalizePath(v);
    if (m_ffmpegPath == normalized) return;
    m_ffmpegPath = normalized;
    QSettings().setValue(QStringLiteral("ffmpegPath"), normalized);
    emit ffmpegPathChanged();
}

void Settings::resetDownloadFolder()
{
    setDownloadFolder(QStandardPaths::writableLocation(QStandardPaths::MoviesLocation)
                      + QStringLiteral("/My Video Downloader"));
}

void Settings::setLanguage(const QString &v)
{
    if (m_language == v) return;
    m_language = v;
    QSettings().setValue(QStringLiteral("language"), v);
    applyLanguage(v);
    emit languageChanged();
}

void Settings::applyLanguage(const QString &lang)
{
    if (m_translator) {
        QCoreApplication::removeTranslator(m_translator);
        m_translator->deleteLater();
        m_translator = nullptr;
    }
    QString code = lang;
    if (code == QLatin1String("system") || code.isEmpty() || code == QLatin1String("en"))
        return;
    auto *translator = new QTranslator(this);
    const QString file = QStringLiteral(":/i18n/myvideodownloader_") + code;
    if (translator->load(file)) {
        QCoreApplication::installTranslator(translator);
        m_translator = translator;
    } else {
        translator->deleteLater();
    }
}

void Settings::setNotificationsEnabled(bool v)
{
    if (m_notificationsEnabled == v) return;
    m_notificationsEnabled = v;
    QSettings().setValue(QStringLiteral("notificationsEnabled"), v);
    emit notificationsEnabledChanged();
}

void Settings::setNotificationSound(bool v)
{
    if (m_notificationSound == v) return;
    m_notificationSound = v;
    QSettings().setValue(QStringLiteral("notificationSound"), v);
    emit notificationSoundChanged();
}

void Settings::setSpeedLimitKB(int v)
{
    v = qMax(0, v);
    if (m_speedLimitKB == v) return;
    m_speedLimitKB = v;
    QSettings().setValue(QStringLiteral("speedLimitKB"), v);
    emit speedLimitKBChanged();
}

void Settings::setProxyType(const QString &v)
{
    if (m_proxyType == v) return;
    m_proxyType = v;
    QSettings().setValue(QStringLiteral("proxyType"), v);
    emit proxyTypeChanged();
}

void Settings::setProxyHost(const QString &v)
{
    if (m_proxyHost == v) return;
    m_proxyHost = v;
    QSettings().setValue(QStringLiteral("proxyHost"), v);
    emit proxyHostChanged();
}

void Settings::setProxyPort(int v)
{
    if (m_proxyPort == v) return;
    m_proxyPort = v;
    QSettings().setValue(QStringLiteral("proxyPort"), v);
    emit proxyPortChanged();
}

void Settings::setProxyUser(const QString &v)
{
    if (m_proxyUser == v) return;
    m_proxyUser = v;
    QSettings().setValue(QStringLiteral("proxyUser"), v);
    emit proxyUserChanged();
}

void Settings::setProxyPassword(const QString &v)
{
    if (m_proxyPassword == v) return;
    m_proxyPassword = v;
    QSettings().setValue(QStringLiteral("proxyPassword"), v);
    emit proxyPasswordChanged();
}

void Settings::setDailyLimitEnabled(bool v)
{
    if (m_dailyLimitEnabled == v) return;
    m_dailyLimitEnabled = v;
    QSettings().setValue(QStringLiteral("dailyLimitEnabled"), v);
    emit dailyLimitEnabledChanged();
}

void Settings::setDailyLimitMB(int v)
{
    v = qMax(0, v);
    if (m_dailyLimitMB == v) return;
    m_dailyLimitMB = v;
    QSettings().setValue(QStringLiteral("dailyLimitMB"), v);
    emit dailyLimitMBChanged();
}

void Settings::setMaxItemsPerDay(int v)
{
    v = qMax(0, v);
    if (m_maxItemsPerDay == v) return;
    m_maxItemsPerDay = v;
    QSettings().setValue(QStringLiteral("maxItemsPerDay"), v);
    emit maxItemsPerDayChanged();
}

void Settings::setYtdlpPath(const QString &v)
{
    const QString normalized = normalizePath(v);
    if (m_ytdlpPath == normalized) return;
    m_ytdlpPath = normalized;
    QSettings().setValue(QStringLiteral("ytdlpPath"), normalized);
    emit ytdlpPathChanged();
}

void Settings::setYtdlpEnabled(bool v)
{
    if (m_ytdlpEnabled == v) return;
    m_ytdlpEnabled = v;
    QSettings().setValue(QStringLiteral("ytdlpEnabled"), v);
    emit ytdlpEnabledChanged();
}

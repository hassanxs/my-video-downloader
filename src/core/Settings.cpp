#include "Settings.h"

#include <QSettings>
#include <QStandardPaths>
#include <QDir>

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
}

void Settings::setDownloadFolder(const QString &v)
{
    if (m_downloadFolder == v) return;
    m_downloadFolder = v;
    QSettings().setValue(QStringLiteral("downloadFolder"), v);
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
    if (m_ffmpegPath == v) return;
    m_ffmpegPath = v;
    QSettings().setValue(QStringLiteral("ffmpegPath"), v);
    emit ffmpegPathChanged();
}

void Settings::resetDownloadFolder()
{
    setDownloadFolder(QStandardPaths::writableLocation(QStandardPaths::MoviesLocation)
                      + QStringLiteral("/My Video Downloader"));
}

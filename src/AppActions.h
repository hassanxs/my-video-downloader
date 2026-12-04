#pragma once

#include <QObject>
#include <QString>

// Bridges QML delegate requests to window-level dialogs.
class AppActions : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;

    Q_INVOKABLE void openConvert(const QString &id) { emit convertRequested(id); }
    Q_INVOKABLE void openSubtitles(const QString &id, const QString &url) { emit subtitlesRequested(id, url); }

signals:
    void convertRequested(const QString &id);
    void subtitlesRequested(const QString &id, const QString &url);
};

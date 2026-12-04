#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QDateTime>
#include <QVariantMap>

class DownloadItem : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString url READ url CONSTANT)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString fileName READ fileName NOTIFY changed)
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY changed)
    Q_PROPERTY(State state READ state NOTIFY changed)
    Q_PROPERTY(QString stateString READ stateString NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(qint64 bytesReceived READ bytesReceived NOTIFY changed)
    Q_PROPERTY(qint64 bytesTotal READ bytesTotal NOTIFY changed)
    Q_PROPERTY(qint64 speed READ speed NOTIFY changed)
    Q_PROPERTY(QString format READ format NOTIFY changed)
    Q_PROPERTY(QString quality READ quality NOTIFY changed)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY changed)
    Q_PROPERTY(QDateTime createdAt READ createdAt CONSTANT)

public:
    enum State {
        Queued,
        Downloading,
        Paused,
        Finished,
        Error,
        Canceled
    };
    Q_ENUM(State)

    explicit DownloadItem(QObject *parent = nullptr);

    QString id() const { return m_id; }
    QString url() const { return m_url; }
    QString title() const { return m_title; }
    QString fileName() const { return m_fileName; }
    QString folder() const { return m_folder; }
    State state() const { return m_state; }
    QString stateString() const;
    double progress() const;
    qint64 bytesReceived() const { return m_bytesReceived; }
    qint64 bytesTotal() const { return m_bytesTotal; }
    qint64 speed() const { return m_speed; }
    QString format() const { return m_format; }
    QString quality() const { return m_quality; }
    QString errorMessage() const { return m_errorMessage; }
    QDateTime createdAt() const { return m_createdAt; }

    void setUrl(const QString &url);
    void setTitle(const QString &title) { if (m_title == title) return; m_title = title; emit changed(); }
    void setFileName(const QString &name) { if (m_fileName == name) return; m_fileName = name; emit changed(); }
    void setFolder(const QString &folder);
    void setState(State state);
    void setBytesReceived(qint64 v) { if (m_bytesReceived == v) return; m_bytesReceived = v; emit changed(); }
    void setBytesTotal(qint64 v) { if (m_bytesTotal == v) return; m_bytesTotal = v; emit changed(); }
    void setSpeed(qint64 v) { if (m_speed == v) return; m_speed = v; emit changed(); }
    void setFormat(const QString &f) { if (m_format == f) return; m_format = f; emit changed(); }
    void setQuality(const QString &q) { if (m_quality == q) return; m_quality = q; emit changed(); }
    void setErrorMessage(const QString &e) { if (m_errorMessage == e) return; m_errorMessage = e; emit changed(); }

    QVariantMap toMap() const;
    static DownloadItem *fromMap(const QVariantMap &map, QObject *parent = nullptr);

signals:
    void changed();

private:
    QString m_id;
    QString m_url;
    QString m_title;
    QString m_fileName;
    QString m_folder;
    State   m_state = Queued;
    qint64  m_bytesReceived = 0;
    qint64  m_bytesTotal = 0;
    qint64  m_speed = 0;
    QString m_format;
    QString m_quality;
    QString m_errorMessage;
    QDateTime m_createdAt;
};

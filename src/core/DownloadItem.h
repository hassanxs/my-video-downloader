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
    Q_PROPERTY(double progressPercent READ progressPercent NOTIFY changed)
    Q_PROPERTY(qint64 bytesReceived READ bytesReceived NOTIFY changed)
    Q_PROPERTY(qint64 bytesTotal READ bytesTotal NOTIFY changed)
    Q_PROPERTY(qint64 speed READ speed NOTIFY changed)
    Q_PROPERTY(QString format READ format NOTIFY changed)
    Q_PROPERTY(QString quality READ quality NOTIFY changed)
    Q_PROPERTY(QString thumbnailUrl READ thumbnailUrl NOTIFY changed)
    Q_PROPERTY(QString author READ author NOTIFY changed)
    Q_PROPERTY(QString serviceId READ serviceId NOTIFY changed)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY changed)
    Q_PROPERTY(QDateTime createdAt READ createdAt CONSTANT)
    Q_PROPERTY(State state READ state NOTIFY changed)
    Q_PROPERTY(StreamType streamType READ streamType NOTIFY changed)
    Q_PROPERTY(qint64 durationSeconds READ durationSeconds NOTIFY changed)
    Q_PROPERTY(QString headers READ headers NOTIFY changed)
    Q_PROPERTY(QString secondaryUrl READ secondaryUrl NOTIFY changed)
    Q_PROPERTY(QString captionUrl READ captionUrl NOTIFY changed)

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

    enum StreamType {
        Progressive,
        Hls,
        Dash,
        Adaptive
    };
    Q_ENUM(StreamType)

    explicit DownloadItem(QObject *parent = nullptr);

    QString id() const { return m_id; }
    QString url() const { return m_url; }
    QString title() const { return m_title; }
    QString fileName() const { return m_fileName; }
    QString folder() const { return m_folder; }
    State state() const { return m_state; }
    QString stateString() const;
    double progress() const;
    double progressPercent() const { return m_manualProgress >= 0 ? m_manualProgress : progress(); }
    void setProgressPercent(double v) { if (m_manualProgress == v) return; m_manualProgress = v; emit changed(); }
    qint64 bytesReceived() const { return m_bytesReceived; }
    qint64 bytesTotal() const { return m_bytesTotal; }
    qint64 speed() const { return m_speed; }
    QString format() const { return m_format; }
    QString quality() const { return m_quality; }
    QString thumbnailUrl() const { return m_thumbnailUrl; }
    QString author() const { return m_author; }
    QString serviceId() const { return m_serviceId; }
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
    void setThumbnailUrl(const QString &u) { if (m_thumbnailUrl == u) return; m_thumbnailUrl = u; emit changed(); }
    void setAuthor(const QString &a) { if (m_author == a) return; m_author = a; emit changed(); }
    void setServiceId(const QString &s) { if (m_serviceId == s) return; m_serviceId = s; emit changed(); }
    void setErrorMessage(const QString &e) { if (m_errorMessage == e) return; m_errorMessage = e; emit changed(); }
    StreamType streamType() const { return m_streamType; }
    void setStreamType(StreamType t) { if (m_streamType == t) return; m_streamType = t; emit changed(); }
    qint64 durationSeconds() const { return m_durationSeconds; }
    void setDurationSeconds(qint64 v) { if (m_durationSeconds == v) return; m_durationSeconds = v; emit changed(); }
    QString headers() const { return m_headers; }
    void setHeaders(const QString &h) { if (m_headers == h) return; m_headers = h; emit changed(); }
    QString secondaryUrl() const { return m_secondaryUrl; }
    void setSecondaryUrl(const QString &u) { if (m_secondaryUrl == u) return; m_secondaryUrl = u; emit changed(); }
    QString captionUrl() const { return m_captionUrl; }
    void setCaptionUrl(const QString &u) { if (m_captionUrl == u) return; m_captionUrl = u; emit changed(); }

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
    double  m_manualProgress = -1.0;
    QString m_format;
    QString m_quality;
    QString m_thumbnailUrl;
    QString m_author;
    QString m_serviceId;
    QString m_errorMessage;
    StreamType m_streamType = Progressive;
    qint64 m_durationSeconds = 0;
    QString m_headers;
    QString m_secondaryUrl;
    QString m_captionUrl;
    QDateTime m_createdAt;
};

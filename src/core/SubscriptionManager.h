#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class Settings;
class Database;
class DownloadManager;
class QNetworkAccessManager;
class QTimer;

// Client-side subscriptions: remember a channel / playlist page, periodically
// check it and (optionally) queue new items. No account, no licensing.
class SubscriptionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int checkIntervalMinutes READ checkIntervalMinutes
               WRITE setCheckIntervalMinutes NOTIFY checkIntervalMinutesChanged)
public:
    SubscriptionManager(Settings *settings, Database *database,
                        DownloadManager *downloadManager, QObject *parent = nullptr);
    ~SubscriptionManager() override;

    int count() const { return m_subscriptions.size(); }
    int checkIntervalMinutes() const { return m_checkIntervalMinutes; }

    void setCheckIntervalMinutes(int minutes);

    Q_INVOKABLE void add(const QString &url);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void checkNow(const QString &id); // empty id = check all
    Q_INVOKABLE QVariantMap get(const QString &id) const;
    Q_INVOKABLE void setAutoDownload(const QString &id, bool enabled);
    Q_INVOKABLE QVariantList list() const { return m_subscriptions; }

signals:
    void changed();
    void checkIntervalMinutesChanged();
    void message(const QString &title, const QString &text, const QString &type);

private slots:
    void onReplyFinished();

private:
    void load();
    void persist(const QVariantMap &values) const;
    void checkSubscription(const QVariantMap &sub);
    void handleCheckResult(const QString &id, const QString &videoId,
                           const QString &title, const QString &error);
    static QString detectService(const QString &url);
    static QString extractVideoId(const QString &html);
    void replaceSubscription(const QString &id, const QVariantMap &updated);

    Settings *m_settings = nullptr;
    Database *m_database = nullptr;
    DownloadManager *m_downloadManager = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    QTimer *m_timer = nullptr;
    int m_checkIntervalMinutes = 30;
    QVariantList m_subscriptions;
};

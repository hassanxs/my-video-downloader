#pragma once

#include <QObject>
#include <QList>
#include <QVariantList>

class DownloadItem;

// SQLite persistence for download items (via Qt SQL).
class Database : public QObject
{
    Q_OBJECT
public:
    explicit Database(QObject *parent = nullptr);
    ~Database() override;

    bool open(const QString &path);
    void close();

    bool saveItem(DownloadItem *item);
    bool removeItem(const QString &id);
    QVariantList loadItems();

    bool saveSubscription(const QVariantMap &values);
    bool removeSubscription(const QString &id);
    QVariantList loadSubscriptions();
    bool updateSubscription(const QString &id, const QVariantMap &values);

private:
    bool createSchema();

    QString m_path;
    bool m_open = false;
};

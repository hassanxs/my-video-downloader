#include "Database.h"
#include "DownloadItem.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDateTime>
#include <QDebug>

Database::Database(QObject *parent)
    : QObject(parent)
{
}

Database::~Database()
{
    close();
}

bool Database::open(const QString &path)
{
    m_path = path;
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                QStringLiteral("myvideodownloader"));
    db.setDatabaseName(path);
    if (!db.open()) {
        qWarning() << "Database: cannot open" << path << db.lastError().text();
        return false;
    }
    m_open = createSchema();
    return m_open;
}

void Database::close()
{
    if (m_open) {
        QSqlDatabase::database(QStringLiteral("myvideodownloader")).close();
        QSqlDatabase::removeDatabase(QStringLiteral("myvideodownloader"));
        m_open = false;
    }
}

static bool ensureColumn(QSqlDatabase &db, const QString &table,
                         const QString &column, const QString &type)
{
    QSqlQuery info(db);
    if (!info.exec(QStringLiteral("PRAGMA table_info(%1)").arg(table)))
        return false;
    while (info.next()) {
        if (info.value(1).toString() == column)
            return true;
    }
    QSqlQuery alter(db);
    if (!alter.exec(QStringLiteral("ALTER TABLE %1 ADD COLUMN %2 %3")
                       .arg(table, column, type))) {
        qWarning() << "Database: cannot add column" << column << alter.lastError().text();
        return false;
    }
    return true;
}

bool Database::createSchema()
{
    QSqlDatabase db = QSqlDatabase::database(QStringLiteral("myvideodownloader"));
    QSqlQuery q(db);
    const QString sql = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS download_items ("
        " id TEXT PRIMARY KEY,"
        " url TEXT,"
        " title TEXT,"
        " fileName TEXT,"
        " folder TEXT,"
        " state INTEGER,"
        " bytesReceived INTEGER,"
        " bytesTotal INTEGER,"
        " format TEXT,"
        " quality TEXT,"
        " errorMessage TEXT,"
        " createdAt TEXT"
        ")");
    if (!q.exec(sql)) {
        qWarning() << "Database: schema error" << q.lastError().text();
        return false;
    }

    // M6: metadata used by the media list / details panel.
    const QList<QPair<QString, QString>> columns = {
        { QStringLiteral("thumbnailUrl"), QStringLiteral("TEXT") },
        { QStringLiteral("author"), QStringLiteral("TEXT") },
        { QStringLiteral("serviceId"), QStringLiteral("TEXT") },
        { QStringLiteral("durationSeconds"), QStringLiteral("INTEGER") },
        { QStringLiteral("streamType"), QStringLiteral("INTEGER") },
        { QStringLiteral("secondaryUrl"), QStringLiteral("TEXT") },
        { QStringLiteral("captionUrl"), QStringLiteral("TEXT") },
        { QStringLiteral("headers"), QStringLiteral("TEXT") },
    };
    for (const auto &c : columns) {
        if (!ensureColumn(db, QStringLiteral("download_items"), c.first, c.second))
            return false;
    }

    QSqlQuery sub(db);
    const QString subSql = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS subscriptions ("
        " id TEXT PRIMARY KEY,"
        " url TEXT,"
        " title TEXT,"
        " serviceId TEXT,"
        " lastKey TEXT,"
        " lastChecked TEXT,"
        " autoDownload INTEGER DEFAULT 1"
        ")");
    if (!sub.exec(subSql)) {
        qWarning() << "Database: subscriptions schema error" << sub.lastError().text();
        return false;
    }
    ensureColumn(db, QStringLiteral("subscriptions"),
                 QStringLiteral("createdAt"), QStringLiteral("TEXT"));
    return true;
}

bool Database::saveItem(DownloadItem *item)
{
    if (!m_open) return false;
    QSqlQuery q(QSqlDatabase::database(QStringLiteral("myvideodownloader")));
    q.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO download_items "
        "(id,url,title,fileName,folder,state,bytesReceived,bytesTotal,format,quality,"
        "thumbnailUrl,author,serviceId,durationSeconds,streamType,secondaryUrl,captionUrl,"
        "headers,errorMessage,createdAt) "
        "VALUES (:id,:url,:title,:fileName,:folder,:state,:bytesReceived,:bytesTotal,:format,:quality,"
        ":thumbnailUrl,:author,:serviceId,:durationSeconds,:streamType,:secondaryUrl,:captionUrl,"
        ":headers,:errorMessage,:createdAt)"));
    q.bindValue(QStringLiteral(":id"), item->id());
    q.bindValue(QStringLiteral(":url"), item->url());
    q.bindValue(QStringLiteral(":title"), item->title());
    q.bindValue(QStringLiteral(":fileName"), item->fileName());
    q.bindValue(QStringLiteral(":folder"), item->folder());
    q.bindValue(QStringLiteral(":state"), int(item->state()));
    q.bindValue(QStringLiteral(":bytesReceived"), item->bytesReceived());
    q.bindValue(QStringLiteral(":bytesTotal"), item->bytesTotal());
    q.bindValue(QStringLiteral(":format"), item->format());
    q.bindValue(QStringLiteral(":quality"), item->quality());
    q.bindValue(QStringLiteral(":thumbnailUrl"), item->thumbnailUrl());
    q.bindValue(QStringLiteral(":author"), item->author());
    q.bindValue(QStringLiteral(":serviceId"), item->serviceId());
    q.bindValue(QStringLiteral(":durationSeconds"), item->durationSeconds());
    q.bindValue(QStringLiteral(":streamType"), int(item->streamType()));
    q.bindValue(QStringLiteral(":secondaryUrl"), item->secondaryUrl());
    q.bindValue(QStringLiteral(":captionUrl"), item->captionUrl());
    q.bindValue(QStringLiteral(":headers"), item->headers());
    q.bindValue(QStringLiteral(":errorMessage"), item->errorMessage());
    q.bindValue(QStringLiteral(":createdAt"), item->createdAt().toString(Qt::ISODate));
    if (!q.exec()) {
        qWarning() << "Database: save error" << q.lastError().text();
        return false;
    }
    return true;
}

bool Database::removeItem(const QString &id)
{
    if (!m_open) return false;
    QSqlQuery q(QSqlDatabase::database(QStringLiteral("myvideodownloader")));
    q.prepare(QStringLiteral("DELETE FROM download_items WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

bool Database::saveSubscription(const QVariantMap &values)
{
    if (!m_open) return false;
    QSqlQuery q(QSqlDatabase::database(QStringLiteral("myvideodownloader")));
    q.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO subscriptions "
        "(id,url,title,serviceId,lastKey,lastChecked,autoDownload,createdAt) "
        "VALUES (:id,:url,:title,:serviceId,:lastKey,:lastChecked,:autoDownload,:createdAt)"));
    const QString id = values.value(QStringLiteral("id")).toString();
    q.bindValue(QStringLiteral(":id"), id);
    q.bindValue(QStringLiteral(":url"), values.value(QStringLiteral("url")));
    q.bindValue(QStringLiteral(":title"), values.value(QStringLiteral("title")));
    q.bindValue(QStringLiteral(":serviceId"), values.value(QStringLiteral("serviceId")));
    q.bindValue(QStringLiteral(":lastKey"), values.value(QStringLiteral("lastKey")));
    q.bindValue(QStringLiteral(":lastChecked"), values.value(QStringLiteral("lastChecked")));
    q.bindValue(QStringLiteral(":autoDownload"),
                values.value(QStringLiteral("autoDownload"), 1).toInt());
    q.bindValue(QStringLiteral(":createdAt"),
                values.value(QStringLiteral("createdAt"),
                            QDateTime::currentDateTimeUtc().toString(Qt::ISODate)));
    if (!q.exec()) {
        qWarning() << "Database: save subscription error" << q.lastError().text();
        return false;
    }
    return true;
}

bool Database::removeSubscription(const QString &id)
{
    if (!m_open) return false;
    QSqlQuery q(QSqlDatabase::database(QStringLiteral("myvideodownloader")));
    q.prepare(QStringLiteral("DELETE FROM subscriptions WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

QVariantList Database::loadSubscriptions()
{
    QVariantList result;
    if (!m_open) return result;
    QSqlQuery q(QSqlDatabase::database(QStringLiteral("myvideodownloader")));
    if (!q.exec(QStringLiteral("SELECT * FROM subscriptions ORDER BY createdAt DESC")))
        return result;
    const QStringList cols = QStringList()
        << QStringLiteral("id") << QStringLiteral("url") << QStringLiteral("title")
        << QStringLiteral("serviceId") << QStringLiteral("lastKey")
        << QStringLiteral("lastChecked") << QStringLiteral("autoDownload")
        << QStringLiteral("createdAt");
    while (q.next()) {
        QVariantMap m;
        for (const QString &c : cols)
            m.insert(c, q.value(c));
        result.append(m);
    }
    return result;
}

bool Database::updateSubscription(const QString &id, const QVariantMap &values)
{
    if (!m_open) return false;
    QSqlQuery q(QSqlDatabase::database(QStringLiteral("myvideodownloader")));
    QStringList sets;
    QStringList keys = values.keys();
    for (const QString &k : keys)
        sets << QStringLiteral("%1 = :%1").arg(k);
    if (sets.isEmpty())
        return false;
    q.prepare(QStringLiteral("UPDATE subscriptions SET %1 WHERE id = :id").arg(sets.join(QStringLiteral(", "))));
    for (const QString &k : keys)
        q.bindValue(QStringLiteral(":") + k, values.value(k));
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec();
}

QVariantList Database::loadItems()
{
    QVariantList result;
    if (!m_open) return result;
    QSqlQuery q(QSqlDatabase::database(QStringLiteral("myvideodownloader")));
    if (!q.exec(QStringLiteral("SELECT * FROM download_items ORDER BY createdAt DESC")))
        return result;
    const QStringList cols = QStringList()
        << QStringLiteral("id") << QStringLiteral("url") << QStringLiteral("title")
        << QStringLiteral("fileName") << QStringLiteral("folder") << QStringLiteral("state")
        << QStringLiteral("bytesReceived") << QStringLiteral("bytesTotal")
        << QStringLiteral("format") << QStringLiteral("quality")
        << QStringLiteral("thumbnailUrl") << QStringLiteral("author") << QStringLiteral("serviceId")
        << QStringLiteral("durationSeconds") << QStringLiteral("streamType")
        << QStringLiteral("secondaryUrl") << QStringLiteral("captionUrl")
        << QStringLiteral("headers") << QStringLiteral("errorMessage")
        << QStringLiteral("createdAt");
    while (q.next()) {
        QVariantMap m;
        for (const QString &c : cols)
            m.insert(c, q.value(c));
        result.append(m);
    }
    return result;
}

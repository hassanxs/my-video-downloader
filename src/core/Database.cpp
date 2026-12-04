#include "Database.h"
#include "DownloadItem.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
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

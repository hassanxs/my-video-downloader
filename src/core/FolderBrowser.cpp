#include "FolderBrowser.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>

#include <algorithm>

FolderBrowser::FolderBrowser(QObject *parent)
    : QAbstractListModel(parent)
{
}

void FolderBrowser::open(const QString &path)
{
    const QFileInfo info(path);
    QString dir = path;
    if (!info.isDir())
        dir = info.absolutePath();
    if (dir.isEmpty() || !QDir(dir).exists())
        dir = QDir::homePath();
    if (m_folder == dir)
        return;
    m_folder = dir;
    emit folderChanged();
    refresh();
}

void FolderBrowser::cdUp()
{
    if (m_folder.isEmpty())
        return;
    QDir dir(m_folder);
    if (dir.cdUp())
        open(dir.absolutePath());
}

void FolderBrowser::setShowFiles(bool on)
{
    if (m_showFiles == on)
        return;
    m_showFiles = on;
    emit showFilesChanged();
    refresh();
}

void FolderBrowser::setNameFilters(const QStringList &filters)
{
    if (m_nameFilters == filters)
        return;
    m_nameFilters = filters;
    emit nameFiltersChanged();
    refresh();
}

int FolderBrowser::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_entries.size();
}

QVariant FolderBrowser::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return QVariant();
    const Entry &e = m_entries.at(index.row());
    switch (role) {
    case NameRole: return e.name;
    case PathRole: return e.path;
    case IsDirRole: return e.isDir;
    default: return QVariant();
    }
}

QHash<int, QByteArray> FolderBrowser::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[NameRole] = "fileName";
    roles[PathRole] = "filePath";
    roles[IsDirRole] = "fileIsDir";
    return roles;
}

QString FolderBrowser::filePath(int row) const
{
    if (row < 0 || row >= m_entries.size())
        return QString();
    return m_entries.at(row).path;
}

bool FolderBrowser::isDirectory(int row) const
{
    if (row < 0 || row >= m_entries.size())
        return false;
    return m_entries.at(row).isDir;
}

void FolderBrowser::refresh()
{
    beginResetModel();
    m_entries.clear();

    QDir dir(m_folder);
    if (!dir.exists()) {
        endResetModel();
        return;
    }

    QDir::Filters filters = QDir::Dirs | QDir::NoDotAndDotDot | QDir::Readable;
    if (m_showFiles)
        filters |= QDir::Files;

    const QList<QFileInfo> infos = dir.entryInfoList(filters, QDir::IgnoreCase);

    QList<Entry> dirs;
    QList<Entry> files;
    for (const QFileInfo &fi : infos) {
        Entry e;
        e.name = fi.fileName();
        e.path = fi.absoluteFilePath();
        e.isDir = fi.isDir();
        // Apply name filters only to files.
        if (!e.isDir && !m_nameFilters.isEmpty()) {
            bool match = false;
            for (const QString &pattern : m_nameFilters) {
                const QRegularExpression re = QRegularExpression::fromWildcard(pattern, Qt::CaseInsensitive);
                if (re.match(e.name).hasMatch()) {
                    match = true;
                    break;
                }
            }
            if (!match)
                continue;
        }
        if (e.isDir)
            dirs.append(e);
        else
            files.append(e);
    }
    std::sort(dirs.begin(), dirs.end(), [](const Entry &a, const Entry &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    std::sort(files.begin(), files.end(), [](const Entry &a, const Entry &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    m_entries = dirs + files;
    endResetModel();
}

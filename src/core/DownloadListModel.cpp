#include "DownloadListModel.h"
#include "DownloadManager.h"
#include "DownloadItem.h"

DownloadListModel::DownloadListModel(DownloadManager *manager, QObject *parent)
    : QAbstractListModel(parent)
    , m_manager(manager)
{
    connect(manager, &DownloadManager::itemsChanged, this, &DownloadListModel::onItemsChanged);
    connect(manager, &DownloadManager::itemChanged, this, [this](DownloadItem *item) {
        const int row = m_manager->items().indexOf(item);
        if (row >= 0) {
            const QModelIndex idx = index(row, 0);
            emit dataChanged(idx, idx);
        }
    });
}

void DownloadListModel::onItemsChanged()
{
    beginResetModel();
    endResetModel();
    emit countChanged();
}

int DownloadListModel::itemCount() const
{
    return m_manager->count();
}

int DownloadListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_manager->items().size();
}

QVariant DownloadListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();
    const QList<DownloadItem*> items = m_manager->items();
    if (index.row() < 0 || index.row() >= items.size())
        return QVariant();
    DownloadItem *item = items.at(index.row());
    switch (role) {
    case IdRole: return item->id();
    case UrlRole: return item->url();
    case TitleRole: return item->title();
    case FileNameRole: return item->fileName();
    case FolderRole: return item->folder();
    case StateRole: return int(item->state());
    case StateStringRole: return item->stateString();
    case ProgressRole: return item->progress();
    case BytesReceivedRole: return item->bytesReceived();
    case BytesTotalRole: return item->bytesTotal();
    case SpeedRole: return item->speed();
    case FormatRole: return item->format();
    case QualityRole: return item->quality();
    case ErrorMessageRole: return item->errorMessage();
    case CaptionUrlRole: return item->captionUrl();
    default: return QVariant();
    }
}

QHash<int, QByteArray> DownloadListModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "itemId";
    roles[UrlRole] = "url";
    roles[TitleRole] = "title";
    roles[FileNameRole] = "fileName";
    roles[FolderRole] = "folder";
    roles[StateRole] = "state";
    roles[StateStringRole] = "stateString";
    roles[ProgressRole] = "progress";
    roles[BytesReceivedRole] = "bytesReceived";
    roles[BytesTotalRole] = "bytesTotal";
    roles[SpeedRole] = "speed";
    roles[FormatRole] = "format";
    roles[QualityRole] = "quality";
    roles[ErrorMessageRole] = "errorMessage";
    roles[CaptionUrlRole] = "captionUrl";
    return roles;
}

#include "MediaProxyModel.h"
#include "DownloadListModel.h"

#include <QDateTime>
#include <QStringList>

MediaProxyModel::MediaProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
    setSortRole(DownloadListModel::CreatedAtRole);
    sort(0, Qt::DescendingOrder);
}

void MediaProxyModel::setFilterText(const QString &text)
{
    if (m_filterText == text)
        return;
    m_filterText = text;
    emit filterTextChanged();
    invalidateFilter();
}

void MediaProxyModel::setCategory(int category)
{
    if (m_category == category)
        return;
    m_category = category;
    emit categoryChanged();
    invalidateFilter();
}

void MediaProxyModel::setSortMode(int mode)
{
    if (m_sortMode == mode)
        return;
    m_sortMode = mode;
    emit sortModeChanged();
    invalidate();
}

QString MediaProxyModel::idAt(int row) const
{
    return data(index(row, 0), DownloadListModel::IdRole).toString();
}

bool MediaProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (!matchesCategory(sourceRow, sourceParent))
        return false;

    if (m_filterText.trimmed().isEmpty())
        return true;

    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    const QStringList haystack = {
        sourceModel()->data(idx, DownloadListModel::TitleRole).toString(),
        sourceModel()->data(idx, DownloadListModel::FileNameRole).toString(),
        sourceModel()->data(idx, DownloadListModel::AuthorRole).toString(),
        sourceModel()->data(idx, DownloadListModel::ServiceIdRole).toString(),
        sourceModel()->data(idx, DownloadListModel::UrlRole).toString()
    };
    const QString needle = m_filterText.trimmed();
    for (const QString &value : haystack) {
        if (value.contains(needle, Qt::CaseInsensitive))
            return true;
    }
    return false;
}

bool MediaProxyModel::matchesCategory(int sourceRow, const QModelIndex &sourceParent) const
{
    if (m_category == All)
        return true;

    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    const QString format = sourceModel()->data(idx, DownloadListModel::FormatRole)
                                .toString().toLower();
    const int state = sourceModel()->data(idx, DownloadListModel::StateRole).toInt();
    const QString url = sourceModel()->data(idx, DownloadListModel::UrlRole).toString();

    auto isAudio = [&format]() {
        static const QStringList audio = { QStringLiteral("m4a"), QStringLiteral("mp3"),
                                           QStringLiteral("aac"), QStringLiteral("ogg"),
                                           QStringLiteral("opus"), QStringLiteral("flac"),
                                           QStringLiteral("wav") };
        return audio.contains(format);
    };
    auto isVideo = [&format, &isAudio]() {
        if (isAudio())
            return false;
        static const QStringList video = { QStringLiteral("mp4"), QStringLiteral("mkv"),
                                           QStringLiteral("webm"), QStringLiteral("avi"),
                                           QStringLiteral("mov"), QStringLiteral("flv"),
                                           QStringLiteral("m4v"), QStringLiteral("ts") };
        return video.contains(format) || format.isEmpty();
    };

    switch (m_category) {
    case Video: return isVideo();
    case Audio: return isAudio();
    case Processed: return state == 3 /* Finished */ || state == 5 /* Canceled */;
    case Playlists:
        return url.contains(QStringLiteral("list=")) || url.contains(QStringLiteral("/playlist"));
    case Channels:
        return url.contains(QStringLiteral("/channel/")) || url.contains(QStringLiteral("/@"))
               || url.contains(QStringLiteral("/user/")) || url.contains(QStringLiteral("/c/"));
    case Subscriptions:
        // M8 flags items created from a subscription; until then none match.
        return false;
    default:
        return true;
    }
}

bool MediaProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    switch (m_sortMode) {
    case DateNewest:
        return left.data(DownloadListModel::CreatedAtRole).toDateTime()
               > right.data(DownloadListModel::CreatedAtRole).toDateTime();
    case DateOldest:
        return left.data(DownloadListModel::CreatedAtRole).toDateTime()
               < right.data(DownloadListModel::CreatedAtRole).toDateTime();
    case NameAscending:
        return left.data(DownloadListModel::TitleRole).toString()
               .compare(right.data(DownloadListModel::TitleRole).toString(),
                        Qt::CaseInsensitive) < 0;
    case NameDescending:
        return left.data(DownloadListModel::TitleRole).toString()
               .compare(right.data(DownloadListModel::TitleRole).toString(),
                        Qt::CaseInsensitive) > 0;
    case LargestFirst:
        return left.data(DownloadListModel::BytesTotalRole).toLongLong()
               > right.data(DownloadListModel::BytesTotalRole).toLongLong();
    case StateOrder: {
        const int lp = left.data(DownloadListModel::StateRole).toInt();
        const int rp = right.data(DownloadListModel::StateRole).toInt();
        if (lp != rp)
            return lp < rp;
        return left.data(DownloadListModel::CreatedAtRole).toDateTime()
               > right.data(DownloadListModel::CreatedAtRole).toDateTime();
    }
    default:
        return QSortFilterProxyModel::lessThan(left, right);
    }
}

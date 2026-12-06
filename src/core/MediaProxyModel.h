#pragma once

#include <QSortFilterProxyModel>

// Adds the search box, category tabs and sort menu over DownloadListModel.
class MediaProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(int category READ category WRITE setCategory NOTIFY categoryChanged)
    Q_PROPERTY(int sortMode READ sortMode WRITE setSortMode NOTIFY sortModeChanged)
public:
    enum Category {
        All,
        Video,
        Audio,
        Playlists,
        Channels,
        Subscriptions,
        Processed
    };
    Q_ENUM(Category)

    enum SortMode {
        DateNewest,
        DateOldest,
        NameAscending,
        NameDescending,
        LargestFirst,
        StateOrder
    };
    Q_ENUM(SortMode)

    explicit MediaProxyModel(QObject *parent = nullptr);

    QString filterText() const { return m_filterText; }
    int category() const { return m_category; }
    int sortMode() const { return m_sortMode; }

    void setFilterText(const QString &text);
    void setCategory(int category);
    void setSortMode(int mode);

    Q_INVOKABLE QString idAt(int row) const;
    Q_INVOKABLE int count() const { return rowCount(); }

signals:
    void filterTextChanged();
    void categoryChanged();
    void sortModeChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    bool matchesCategory(int sourceRow, const QModelIndex &sourceParent) const;

    QString m_filterText;
    int m_category = All;
    int m_sortMode = DateNewest;
};

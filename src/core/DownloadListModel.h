#pragma once

#include <QAbstractListModel>

class DownloadManager;

class DownloadListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ itemCount NOTIFY countChanged)
public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        UrlRole,
        TitleRole,
        FileNameRole,
        FolderRole,
        StateRole,
        StateStringRole,
        ProgressRole,
        BytesReceivedRole,
        BytesTotalRole,
        SpeedRole,
        FormatRole,
        QualityRole,
        ErrorMessageRole,
        CaptionUrlRole
    };
    explicit DownloadListModel(DownloadManager *manager, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int itemCount() const;

signals:
    void countChanged();

private slots:
    void onItemsChanged();

private:
    DownloadManager *m_manager = nullptr;
};

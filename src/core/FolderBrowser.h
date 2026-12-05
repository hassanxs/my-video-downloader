#pragma once

#include <QAbstractListModel>
#include <QStringList>

// Read-only directory listing used by the in-app path picker.
class FolderBrowser : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString folder READ folder WRITE open NOTIFY folderChanged)
    Q_PROPERTY(bool showFiles READ showFiles WRITE setShowFiles NOTIFY showFilesChanged)
    Q_PROPERTY(QStringList nameFilters READ nameFilters WRITE setNameFilters NOTIFY nameFiltersChanged)
public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        PathRole,
        IsDirRole
    };

    explicit FolderBrowser(QObject *parent = nullptr);

    QString folder() const { return m_folder; }
    bool showFiles() const { return m_showFiles; }
    QStringList nameFilters() const { return m_nameFilters; }

    void open(const QString &path);
    void cdUp();
    void setShowFiles(bool on);
    void setNameFilters(const QStringList &filters);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QString filePath(int row) const;
    Q_INVOKABLE bool isDirectory(int row) const;

signals:
    void folderChanged();
    void showFilesChanged();
    void nameFiltersChanged();

private:
    void refresh();

    struct Entry {
        QString name;
        QString path;
        bool isDir;
    };

    QString m_folder;
    bool m_showFiles = true;
    QStringList m_nameFilters;
    QList<Entry> m_entries;
};

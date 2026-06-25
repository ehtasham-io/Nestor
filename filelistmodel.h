#ifndef FILELISTMODEL_H
#define FILELISTMODEL_H

#include <QAbstractListModel>
#include <QFileInfo>
#include <QVector>
#include <QHash>

class FileListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    explicit FileListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    void setFileList(const QVector<QFileInfo> &files);

    // Sorting Support
    enum SortType { ByName, BySize };
    Q_ENUM(SortType)
    void sortFiles(SortType type);
    void setListMode(bool enabled);

    // Search Support (Hybrid Hash+Linear)
    int findFileIndex(const QString &name);

private:
    QVector<QFileInfo> m_fileList;
    QHash<QString, int> m_fileIndexMap;
    bool m_isListMode = false;

    void rebuildHashMap();
    void mergeSort(QVector<QFileInfo> &list, SortType type);
    void merge(QVector<QFileInfo> &left, QVector<QFileInfo> &right, QVector<QFileInfo> &result, SortType type);
    bool compare(const QFileInfo &a, const QFileInfo &b, SortType type);
};

#endif

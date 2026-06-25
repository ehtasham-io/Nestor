#include "filelistmodel.h"
#include <QFileIconProvider>
#include <QDateTime>
#include <QPainter>
#include <QDir>
#include <QDebug>

//HELPER FUNCTION: Recursive Folder Size Calculation
qint64 getRecursiveFolderSize(const QString &path)
{
    QDir dir(path);
    qint64 totalSize = 0;

    // Get all files and sub-folders (excluding . and ..)
    QFileInfoList list = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);

    for (const QFileInfo &fileInfo : list) {
        if (fileInfo.isDir()) {
            //Recursive call for sub-directories
            totalSize += getRecursiveFolderSize(fileInfo.absoluteFilePath());
        } else {
            //Add file size
            totalSize += fileInfo.size();
        }
    }
    return totalSize;
}

FileListModel::FileListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int FileListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_fileList.size();
}

QVariant FileListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_fileList.size())
        return QVariant();

    const QFileInfo &file = m_fileList.at(index.row());

    //Text Data (Display Name & Details)
    if (role == Qt::DisplayRole) {
        if (m_isListMode) {
            // --- LIST VIEW: Calculate REAL Size ---
            double sizeKB = 0.0;
            if (file.isDir()) {
                sizeKB = getRecursiveFolderSize(file.absoluteFilePath()) / 1024.0;
            } else {
                sizeKB = file.size() / 1024.0;
            }

            QString type = file.isDir() ? "Folder" : file.suffix() + " File";
            QString date = file.lastModified().toString("yyyy-MM-dd");

            // Format: "Name \n Size KB | Type | Date"
            return QString("%1\n%2 KB  |  %3  |  %4")
                .arg(file.fileName())
                .arg(sizeKB, 0, 'f', 1)
                .arg(type)
                .arg(date);
        } else {
            // ICON VIEW: Just the Name
            return file.fileName();
        }
    }

    //Icon Data (Blue Folders)
    if (role == Qt::DecorationRole) {
        QFileIconProvider provider;
        QIcon icon = provider.icon(file);

        if (file.isDir()) {
            QPixmap pixmap = icon.pixmap(64, 64);
            QPainter painter(&pixmap);
            painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);

            painter.fillRect(pixmap.rect(), QColor(0, 130, 255, 200));

            painter.end();
            return pixmap;
        }
        return icon;
    }

    //Tooltip Data (Hover Info - Also Needs Recursive Size)
    if (role == Qt::ToolTipRole) {
        double sizeKB = 0.0;
        if (file.isDir()) {
            sizeKB = getRecursiveFolderSize(file.absoluteFilePath()) / 1024.0;
        } else {
            sizeKB = file.size() / 1024.0;
        }

        return QString("Name: %1\nSize: %2 KB\nType: %3")
            .arg(file.fileName())
            .arg(sizeKB, 0, 'f', 1)
            .arg(file.isDir() ? "Folder" : file.suffix());
    }

    return QVariant();
}

void FileListModel::setListMode(bool enabled)
{
    m_isListMode = enabled;
    beginResetModel();
    endResetModel();
}

void FileListModel::setFileList(const QVector<QFileInfo> &files)
{
    beginResetModel();
    m_fileList = files;
    rebuildHashMap();
    endResetModel();
}

void FileListModel::rebuildHashMap()
{
    m_fileIndexMap.clear();
    for (int i = 0; i < m_fileList.size(); ++i) {
        m_fileIndexMap.insert(m_fileList[i].fileName().toLower(), i);
    }
}

int FileListModel::findFileIndex(const QString &name)
{
    QString searchKey = name.toLower();

    if (m_fileIndexMap.contains(searchKey)) {
        return m_fileIndexMap.value(searchKey);
    }

    for (int i = 0; i < m_fileList.size(); ++i) {
        if (m_fileList[i].fileName().toLower().contains(searchKey)) {
            return i;
        }
    }

    return -1;
}

void FileListModel::sortFiles(SortType type)
{
    beginResetModel();
    mergeSort(m_fileList, type);
    rebuildHashMap();
    endResetModel();
}

void FileListModel::mergeSort(QVector<QFileInfo> &list, SortType type)
{
    if (list.size() <= 1) return;

    int mid = list.size() / 2;
    QVector<QFileInfo> left = list.mid(0, mid);
    QVector<QFileInfo> right = list.mid(mid);

    mergeSort(left, type);
    mergeSort(right, type);

    merge(left, right, list, type);
}

void FileListModel::merge(QVector<QFileInfo> &left, QVector<QFileInfo> &right, QVector<QFileInfo> &result, SortType type)
{
    result.clear();
    int i = 0, j = 0;

    while (i < left.size() && j < right.size()) {
        if (compare(left[i], right[j], type)) {
            result.append(left[i]);
            i++;
        } else {
            result.append(right[j]);
            j++;
        }
    }
    while (i < left.size()) result.append(left[i++]);
    while (j < right.size()) result.append(right[j++]);
}

bool FileListModel::compare(const QFileInfo &a, const QFileInfo &b, SortType type)
{
    if (type == BySize) {
        return a.size() < b.size();
    } else {
        return a.fileName().compare(b.fileName(), Qt::CaseInsensitive) < 0;
    }
}

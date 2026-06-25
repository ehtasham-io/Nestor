#include "filesystemmodel.h"
#include <QFileInfo>
#include <QDir>

FileSystemModel::FileSystemModel(QObject *parent)
    : QAbstractItemModel(parent)
{
    rootNode = new FileNode("Root", true);
}

FileSystemModel::~FileSystemModel()
{
    delete rootNode;
}

void FileSystemModel::setRootPath(const QString &path)
{
    beginResetModel();
    delete rootNode;
    rootNode = new FileNode(path, true);
    setupModelData(path, rootNode);
    endResetModel();
}

void FileSystemModel::setupModelData(const QString &path, FileNode *parent)
{
    QDir dir(path);
    QFileInfoList list = dir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);

    for (const QFileInfo &fileInfo : list) {
        bool isDir = fileInfo.isDir();
        FileNode *childNode = new FileNode(fileInfo.fileName(), isDir, parent);
        parent->appendChild(childNode);

        if (isDir) {
            setupModelData(fileInfo.absoluteFilePath(), childNode);
        }
    }
}

QModelIndex FileSystemModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();

    FileNode *parentNode;

    if (!parent.isValid())
        parentNode = rootNode;
    else
        parentNode = static_cast<FileNode*>(parent.internalPointer());

    FileNode *childItem = parentNode->child(row);
    if (childItem)
        return createIndex(row, column, childItem);

    return QModelIndex();
}

QModelIndex FileSystemModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
        return QModelIndex();

    FileNode *childItem = static_cast<FileNode*>(index.internalPointer());
    FileNode *parentItem = childItem->parent();

    if (parentItem == rootNode)
        return QModelIndex();

    return createIndex(parentItem->row(), 0, parentItem);
}

int FileSystemModel::rowCount(const QModelIndex &parent) const
{
    FileNode *parentNode;
    if (parent.column() > 0)
        return 0;

    if (!parent.isValid())
        parentNode = rootNode;
    else
        parentNode = static_cast<FileNode*>(parent.internalPointer());

    return parentNode->childCount();
}

int FileSystemModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return 1;
}

QVariant FileSystemModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    if (role != Qt::DisplayRole)
        return QVariant();

    FileNode *item = static_cast<FileNode*>(index.internalPointer());
    return item->name();
}

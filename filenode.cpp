#include "filenode.h"

FileNode::FileNode(const QString &name, bool isDirectory, FileNode *parent)
    : m_name(name), m_isDirectory(isDirectory), m_parent(parent)
{
}

FileNode::~FileNode()
{
    qDeleteAll(m_children);
}

QString FileNode::name() const
{
    return m_name;
}

bool FileNode::isDirectory() const
{
    return m_isDirectory;
}

FileNode *FileNode::parent()
{
    return m_parent;
}

void FileNode::appendChild(FileNode *child)
{
    m_children.append(child);
}

FileNode *FileNode::child(int row)
{
    if (row < 0 || row >= m_children.size())
        return nullptr;
    return m_children.at(row);
}

int FileNode::childCount() const
{
    return m_children.count();
}

int FileNode::row() const
{
    if (m_parent)
        return m_parent->m_children.indexOf(const_cast<FileNode*>(this));
    return 0;
}

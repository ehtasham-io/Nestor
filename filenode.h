#ifndef FILENODE_H
#define FILENODE_H

#include <QString>
#include <QList>

class FileNode
{
public:
    explicit FileNode(const QString &name, bool isDirectory, FileNode *parent = nullptr);
    ~FileNode();

    QString name() const;
    bool isDirectory() const;
    FileNode *parent();

    void appendChild(FileNode *child);
    FileNode *child(int row);
    int childCount() const;
    int row() const;

private:
    QString m_name;
    bool m_isDirectory;
    FileNode *m_parent;
    QList<FileNode*> m_children;
};

#endif

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStack>
#include <QQueue>
#include <QDir>
#include <QMenuBar>
#include <QListView>
#include <QMessageBox>

#include "filesystemmodel.h"
#include "filelistmodel.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Existing Slots
    void onTreeViewClicked(const QModelIndex &index);
    void onFileDoubleClicked(const QModelIndex &index);
    void showContextMenu(const QPoint &pos);

    // Basic Operations
    void createNewFolder();
    void deleteItem();
    void renameItem();
    void showProperties();
    void switchToListView();
    void switchToIconView();

    //CLIPBOARD OPERATIONS ---
    void copyItem();
    void cutItem();
    void pasteItem();
    void duplicateItem();

private:
    Ui::MainWindow *ui;

    QListView *listView;

    FileSystemModel *treeModel;
    FileListModel *listModel;

    QStack<QString> backStack;
    QStack<QString> forwardStack;
    QString currentRootPath;

    QQueue<QString> recentFilesQueue;
    QMenu *recentMenu;
    qint64 getFolderSize(const QString &path);

    //CLIPBOARD MEMORY ---
    QString clipboardPath;   // Stores the path of the file we copied/cut
    bool isCutOperation;     // True = Cut (Move), False = Copy

    // Helpers
    void loadDirectory(const QString &path);
    void updateRecentFilesMenu();
    bool copyRecursively(QString sourceFolder, QString destFolder); // Helper for copying folders

    QAction *backAction;
    QAction *forwardAction;
};

#endif // MAINWINDOW_H

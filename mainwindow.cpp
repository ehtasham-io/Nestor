#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QSplitter>
#include <QTreeView>
#include <QVBoxLayout>
#include <QLabel>
#include <QToolBar>
#include <QStyle>
#include <QApplication>
#include <QLineEdit>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QMenu>
#include <QInputDialog>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    //initialize Clipboard variables
    clipboardPath = "";
    isCutOperation = false;

    //layout setup
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    QSplitter *splitter = new QSplitter(Qt::Horizontal);

    QTreeView *treeView = new QTreeView();
    listView = new QListView(); //holding the Icons

    splitter->addWidget(treeView);
    splitter->addWidget(listView);
    mainLayout->addWidget(splitter);

    //set Window Size
    resize(1100, 700);
    splitter->setStretchFactor(0, 1); // Tree takes 1 part
    splitter->setStretchFactor(1, 4); // Icons take 4 parts (Wider)

    //SETUP MODELS
    treeModel = new FileSystemModel(this);
    listModel = new FileListModel(this);

    currentRootPath = "C:/";
    treeModel->setRootPath(currentRootPath);

    treeView->setModel(treeModel);
    listView->setModel(listModel);
    treeView->setColumnWidth(0, 280);

    //ICON GRID MODE
    listView->setViewMode(QListView::IconMode);   //switch to Grid/Icon view
    listView->setIconSize(QSize(64, 64));         //large, modern icons
    listView->setGridSize(QSize(110, 120));       //spacing between items
    listView->setResizeMode(QListView::Adjust);   //reflow icons when resizing
    listView->setWordWrap(true);                  //wrap long filenames
    listView->setUniformItemSizes(true);          //aligning grid perfectly
    listView->setMovement(QListView::Static);     //keep sorted (don't let user drag freely)

    //connect signals
    connect(treeView, &QTreeView::clicked, this, &MainWindow::onTreeViewClicked);
    connect(listView, &QListView::doubleClicked, this, &MainWindow::onFileDoubleClicked);

    //context menu & recent files
    recentMenu = menuBar()->addMenu("Recent Files");
    listView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(listView, &QListView::customContextMenuRequested, this, &MainWindow::showContextMenu);

    //TOOLBAR SETUP
    QToolBar *toolbar = addToolBar("Main Toolbar");
    toolbar->setMovable(false);

    //back button
    const QIcon backIcon = QApplication::style()->standardIcon(QStyle::SP_ArrowBack);
    backAction = new QAction(backIcon, "Back", this);
    backAction->setEnabled(false);
    connect(backAction, &QAction::triggered, this, [this]() {
        if (backStack.isEmpty()) return;
        QString currentPath = windowTitle().remove("Browsing: ");
        forwardStack.push(currentPath);
        loadDirectory(backStack.pop());
    });
    toolbar->addAction(backAction);

    //forward button
    const QIcon forwardIcon = QApplication::style()->standardIcon(QStyle::SP_ArrowForward);
    forwardAction = new QAction(forwardIcon, "Forward", this);
    forwardAction->setEnabled(false);
    connect(forwardAction, &QAction::triggered, this, [this]() {
        if (forwardStack.isEmpty()) return;
        QString currentPath = windowTitle().remove("Browsing: ");
        backStack.push(currentPath);
        loadDirectory(forwardStack.pop());
    });
    toolbar->addAction(forwardAction);

    toolbar->addSeparator();

    //sorting
    QAction *sortNameAction = new QAction("Sort by Name", this);
    connect(sortNameAction, &QAction::triggered, this, [this]() {
        listModel->sortFiles(FileListModel::ByName);
    });
    toolbar->addAction(sortNameAction);

    QAction *sortSizeAction = new QAction("Sort by Size", this);
    connect(sortSizeAction, &QAction::triggered, this, [this]() {
        listModel->sortFiles(FileListModel::BySize);
    });
    toolbar->addAction(sortSizeAction);

    QWidget *spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    toolbar->addWidget(spacer);

    //search bar
    QLineEdit *searchBar = new QLineEdit(this);
    searchBar->setPlaceholderText("Search file...");
    searchBar->setFixedWidth(250);
    toolbar->addWidget(searchBar);

    QMenu *viewMenu = menuBar()->addMenu("View");

    QAction *iconViewAction = viewMenu->addAction("Icon View (Grid)");
    connect(iconViewAction, &QAction::triggered, this, &MainWindow::switchToIconView);

    QAction *listViewAction = viewMenu->addAction("List View (Details)");
    connect(listViewAction, &QAction::triggered, this, &MainWindow::switchToListView);

    connect(searchBar, &QLineEdit::returnPressed, this, [this, searchBar]() {
        QString query = searchBar->text();
        if (query.isEmpty()) return;
        int row = listModel->findFileIndex(query);
        if (row != -1) {
            QModelIndex index = listModel->index(row, 0);
            listView->setCurrentIndex(index);
            listView->scrollTo(index);
            listView->setFocus();
        } else {
            QMessageBox::information(this, "Search Result",
                                     "File not found in the current folder.\n(Note: Search looks at visible files only.)");
        }
    });

    // ---------------------------------------------------------
    //  UI DESIGN: MODERN DARK GRID THEME
    // ---------------------------------------------------------
    ui->statusbar->hide();

    ui->statusbar->hide();

    this->setStyleSheet(R"(
        /* GLOBAL SETTINGS */
        QMainWindow {
            background-color: #1E1E1E; /* Dark Main Background */
        }
        QWidget {
            font-family: 'Segoe UI', sans-serif;
            font-size: 13px;
            color: #F0F0F0; /* Brighter Text */
        }

        /* SIDEBAR (Tree) - MORE GRAYISH */
        QTreeView {
            background-color: #2D2D30; /* Grayish Side Panel */
            border: none;
            border-right: 1px solid #3E3E42;
            outline: none;
            padding-top: 10px;
        }
        QTreeView::item {
            padding: 8px;
            border-radius: 4px;
            margin-right: 8px;
            margin-left: 4px;
        }
        QTreeView::item:hover {
            background-color: #3E3E42; /* Lighter Gray Hover */
        }
        /* LIGHT BLUE GRADIENT SELECTION */
        QTreeView::item:selected {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #00C6FF, stop:1 #0072FF);
            color: #FFFFFF;
            font-weight: bold;
        }

        /* MAIN CONTENT (Icons) */
        QListView {
            background-color: #1E1E1E; /* Keep content area dark for contrast */
            border: none;
            padding: 15px;
            outline: none;
        }
        QListView::item {
            border-radius: 8px;
            padding: 8px;
            color: #E0E0E0;
        }
        QListView::item:hover {
            background-color: rgba(0, 198, 255, 0.15); /* Subtle Light Blue Tint on Hover */
            border: 1px solid rgba(0, 198, 255, 0.3);
        }
        /* LIGHT BLUE GRADIENT SELECTION FOR ICONS */
        QListView::item:selected {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #00C6FF, stop:1 #0072FF);
            color: white;
            border: 1px solid #00C6FF;
        }

        /* TOOLBAR - MORE GRAYISH */
        QToolBar {
            background-color: #2D2D30; /* Matches Side Panel */
            border-bottom: 1px solid #3E3E42;
            padding: 10px;
            spacing: 12px;
        }
        QToolButton {
            background-color: #3E3E42;
            border-radius: 6px;
            padding: 6px 12px;
        }
        QToolButton:hover {
            background-color: #505054;
            border: 1px solid #666;
        }
        QToolButton:pressed {
            background-color: #00C6FF; /* Light Blue Click */
            color: black;
        }

        /* SEARCH BAR */
        QLineEdit {
            background-color: #1E1E1E;
            color: #FFFFFF;
            border: 1px solid #3E3E42;
            border-radius: 14px;
            padding: 5px 12px;
        }
        QLineEdit:focus {
            border: 1px solid #00C6FF; /* Light Blue Glow */
            background-color: #252526;
        }

        /* SCROLLBARS */
        QScrollBar:vertical { border: none; background: #2D2D30; width: 10px; }
        QScrollBar::handle:vertical { background: #555; min-height: 20px; border-radius: 5px; margin: 2px; }
        QScrollBar::handle:vertical:hover { background: #00C6FF; } /* Blue Scrollbar Handle */
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }

        /* MENUS */
        QMenu { background-color: #2D2D30; border: 1px solid #3E3E42; border-radius: 6px; padding: 5px; }
        QMenu::item { padding: 6px 25px; border-radius: 4px; }
        QMenu::item:selected { background-color: #00C6FF; color: white; }

        QSplitter::handle { background: #1E1E1E; }
    )");

    setWindowTitle("Nestor");
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ----------------------------------------------------------------
//  LOGIC IMPLEMENTATION
// ----------------------------------------------------------------

void MainWindow::onTreeViewClicked(const QModelIndex &index)
{
    FileNode *node = static_cast<FileNode*>(index.internalPointer());
    QString fullPath = node->name();
    FileNode *parent = node->parent();

    //reconstruct the path from the tree structure
    while (parent && parent->parent()) {
        fullPath = parent->name() + "/" + fullPath;
        parent = parent->parent();
    }

    //use the variable I set in the constructor
    QDir dir(currentRootPath + "/" + fullPath);

    //handle the case where I click the root (C:/) itself
    if (node->parent() == nullptr) dir.setPath(currentRootPath);

    QString currentPath = windowTitle().remove("Browsing: ");
    if (!currentPath.isEmpty() && currentPath != dir.absolutePath()) {
        backStack.push(currentPath);
        forwardStack.clear();
    }

    loadDirectory(dir.absolutePath());
}

void MainWindow::loadDirectory(const QString &path)
{
    QDir dir(path);
    if (!dir.exists()) return;

    QFileInfoList files = dir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);
    QVector<QFileInfo> fileVector;
    for(const auto &f : files) fileVector.append(f);

    listModel->setFileList(fileVector);
    setWindowTitle("Browsing: " + dir.absolutePath());

    backAction->setEnabled(!backStack.isEmpty());
    forwardAction->setEnabled(!forwardStack.isEmpty());
}

//OPEN FOLDER FROM RIGHT PANEL
void MainWindow::onFileDoubleClicked(const QModelIndex &index)
{
    QString fileName = index.data(Qt::DisplayRole).toString();
    QString currentDir = windowTitle().remove("Browsing: ");
    QString fullPath = currentDir + "/" + fileName;

    QFileInfo fileInfo(fullPath);

    if (fileInfo.exists()) {
        if (fileInfo.isFile()) {
            // 1. Add to Recent Files Queue
            if (!recentFilesQueue.contains(fileName)) {
                recentFilesQueue.enqueue(fileName);
                if (recentFilesQueue.size() > 5) recentFilesQueue.dequeue();
                updateRecentFilesMenu();
            }

            // 2. Open the File (Ask Windows to handle it)
            bool success = QDesktopServices::openUrl(QUrl::fromLocalFile(fullPath));

            // 3. Error Handling (If it fails)
            if (!success) {
                QMessageBox::warning(this, "Error", "Could not open file.\n(No application associated with this file type.)");
            }
        }
        else if (fileInfo.isDir()) {
            // Enter the folder
            QString currentPath = windowTitle().remove("Browsing: ");
            backStack.push(currentPath);
            forwardStack.clear();
            loadDirectory(fullPath);
        }
    }
}

void MainWindow::updateRecentFilesMenu()
{
    recentMenu->clear();
    for (const QString &file : recentFilesQueue) {
        recentMenu->addAction(file);
    }
}

// ----------------------------------------------------------------
//  CLIPBOARD OPERATIONS (COPY/PASTE/DELETE)
// ----------------------------------------------------------------

void MainWindow::showContextMenu(const QPoint &pos)
{
    QModelIndex index = listView->indexAt(pos);
    QMenu contextMenu(this);

    QAction *newFolder = contextMenu.addAction("New Folder");
    connect(newFolder, &QAction::triggered, this, &MainWindow::createNewFolder);

    contextMenu.addSeparator();

    if (!clipboardPath.isEmpty()) {
        QAction *pasteAction = contextMenu.addAction(isCutOperation ? "Paste (Move)" : "Paste");
        connect(pasteAction, &QAction::triggered, this, &MainWindow::pasteItem);
    }

    if (index.isValid()) {
        QAction *copyAction = contextMenu.addAction("Copy");
        connect(copyAction, &QAction::triggered, this, &MainWindow::copyItem);

        QAction *cutAction = contextMenu.addAction("Cut");
        connect(cutAction, &QAction::triggered, this, &MainWindow::cutItem);

        QAction *dupAction = contextMenu.addAction("Duplicate");
        connect(dupAction, &QAction::triggered, this, &MainWindow::duplicateItem);

        QAction *renameAction = contextMenu.addAction("Rename");
        connect(renameAction, &QAction::triggered, this, &MainWindow::renameItem);

        QAction *deleteAction = contextMenu.addAction("Delete");
        connect(deleteAction, &QAction::triggered, this, &MainWindow::deleteItem);

        contextMenu.addSeparator();

        QAction *propAction = contextMenu.addAction("Properties");
        connect(propAction, &QAction::triggered, this, &MainWindow::showProperties);
    }

    contextMenu.exec(listView->mapToGlobal(pos));
}

void MainWindow::copyItem() {
    QModelIndex index = listView->currentIndex();
    if (!index.isValid()) return;
    QString fileName = index.data(Qt::DisplayRole).toString();
    clipboardPath = windowTitle().remove("Browsing: ") + "/" + fileName;
    isCutOperation = false;
}

void MainWindow::cutItem() {
    QModelIndex index = listView->currentIndex();
    if (!index.isValid()) return;
    QString fileName = index.data(Qt::DisplayRole).toString();
    clipboardPath = windowTitle().remove("Browsing: ") + "/" + fileName;
    isCutOperation = true;
}

void MainWindow::pasteItem() {
    if (clipboardPath.isEmpty()) return;

    QString currentDir = windowTitle().remove("Browsing: ");
    QFileInfo srcInfo(clipboardPath);
    QString destPath = currentDir + "/" + srcInfo.fileName();

    if (srcInfo.absoluteFilePath() == destPath) return;

    bool success = false;
    if (isCutOperation) {
        QDir dir;
        success = dir.rename(clipboardPath, destPath);
        if (success) clipboardPath = "";
    } else {
        if (srcInfo.isDir()) {
            success = copyRecursively(clipboardPath, destPath);
        } else {
            success = QFile::copy(clipboardPath, destPath);
        }
    }

    if (success) {
        loadDirectory(currentDir);
    } else {
        QMessageBox::warning(this, "Error", "Operation failed.");
    }
}

void MainWindow::duplicateItem() {
    QModelIndex index = listView->currentIndex();
    if (!index.isValid()) return;

    QString fileName = index.data(Qt::DisplayRole).toString();
    QString currentDir = windowTitle().remove("Browsing: ");
    QString srcPath = currentDir + "/" + fileName;
    QString destPath = currentDir + "/" + fileName + "_Copy";

    QFileInfo srcInfo(srcPath);
    bool success = false;

    if (srcInfo.isDir()) {
        success = copyRecursively(srcPath, destPath);
    } else {
        success = QFile::copy(srcPath, destPath);
    }

    if (success) loadDirectory(currentDir);
}

bool MainWindow::copyRecursively(QString sourceFolder, QString destFolder) {
    QDir sourceDir(sourceFolder);
    if (!sourceDir.exists()) return false;
    QDir destDir(destFolder);
    if (!destDir.exists()) destDir.mkpath(".");

    QStringList files = sourceDir.entryList(QDir::Files);
    for (const QString &file : files) {
        QString srcName = sourceFolder + "/" + file;
        QString destName = destFolder + "/" + file;
        if (!QFile::copy(srcName, destName)) return false;
    }

    QStringList dirs = sourceDir.entryList(QDir::AllDirs | QDir::NoDotAndDotDot);
    for (const QString &dir : dirs) {
        QString srcName = sourceFolder + "/" + dir;
        QString destName = destFolder + "/" + dir;
        if (!copyRecursively(srcName, destName)) return false;
    }
    return true;
}

void MainWindow::createNewFolder() {
    QString currentPath = windowTitle().remove("Browsing: ");
    if (currentPath.isEmpty()) return;

    bool ok;
    QString folderName = QInputDialog::getText(this, "New Folder", "Folder Name:", QLineEdit::Normal, "New Folder", &ok);

    if (ok && !folderName.isEmpty()) {
        QDir dir(currentPath);
        if (dir.mkdir(folderName)) loadDirectory(currentPath);
    }
}

void MainWindow::deleteItem() {
    QModelIndex index = listView->currentIndex();
    if (!index.isValid()) return;

    QString fileName = index.data(Qt::DisplayRole).toString();
    QString currentPath = windowTitle().remove("Browsing: ");
    QString fullPath = currentPath + "/" + fileName;

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Delete", "Delete " + fileName + "?", QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        QFileInfo info(fullPath);
        bool success = false;

        if (info.isDir()) {
            QDir dir(fullPath);
            success = dir.removeRecursively();
        } else {
            QFile file(fullPath);
            success = file.remove();
        }

        if (success) loadDirectory(currentPath);
    }
}


void MainWindow::renameItem()
{
    QModelIndex index = listView->currentIndex();
    if (!index.isValid()) return;

    // 1. Get current file details
    QString oldName = index.data(Qt::DisplayRole).toString();
    QString currentPath = windowTitle().remove("Browsing: ");
    QString oldFullPath = currentPath + "/" + oldName;

    // 2. Ask user for the new name
    bool ok;
    QString newName = QInputDialog::getText(this, "Rename",
                                            "New Name:", QLineEdit::Normal,
                                            oldName, &ok);

    if (ok && !newName.isEmpty() && newName != oldName) {
        QString newFullPath = currentPath + "/" + newName;
        QDir dir(currentPath);

        // 3. Rename the file/folder
        if (dir.rename(oldName, newName)) {
            loadDirectory(currentPath); // Refresh view
        } else {
            QMessageBox::warning(this, "Error", "Failed to rename.\n(Name might already exist or file is in use).");
        }
    }
}


qint64 MainWindow::getFolderSize(const QString &path)
{
    QDir dir(path);
    qint64 size = 0;

    // Get all files and directories (excluding . and ..)
    QFileInfoList list = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);

    for (const QFileInfo &fileInfo : list) {
        if (fileInfo.isDir()) {
            // RECURSION: If it's a folder, dive inside!
            size += getFolderSize(fileInfo.absoluteFilePath());
        } else {
            // BASE CASE: If it's a file, add its size
            size += fileInfo.size();
        }
    }

    return size;
}

// 2. Updated Properties Function
void MainWindow::showProperties()
{
    QModelIndex index = listView->currentIndex();
    if (!index.isValid()) return;

    QString fileName = index.data(Qt::DisplayRole).toString();
    QString currentPath = windowTitle().remove("Browsing: ");
    QString fullPath = currentPath + "/" + fileName;

    QFileInfo info(fullPath);

    // Calculate Size
    double finalSize = 0.0;
    if (info.isDir()) {
        // Use recursive function for folders
        finalSize = getFolderSize(fullPath) / 1024.0;
    } else {
        // Use standard size for files
        finalSize = info.size() / 1024.0;
    }

    QString type = info.isDir() ? "Folder" : info.suffix().toUpper() + " File";
    QString sizeStr = QString::number(finalSize, 'f', 2) + " KB";

    //if it's huge, show in MB
    if (finalSize > 1024) {
        sizeStr = QString::number(finalSize / 1024.0, 'f', 2) + " MB";
    }

    QString created = info.birthTime().toString("yyyy-MM-dd hh:mm AP");
    QString modified = info.lastModified().toString("yyyy-MM-dd hh:mm AP");
    QString path = info.absoluteFilePath();

    QString msg = QString(
                      "<b>Name:</b> %1<br>"
                      "<b>Type:</b> %2<br>"
                      "<b>Size:</b> %3<br><br>"
                      "<b>Location:</b> %4<br>"
                      "<b>Created:</b> %5<br>"
                      "<b>Modified:</b> %6"
                      ).arg(fileName, type, sizeStr, path, created, modified);

    QMessageBox::information(this, "Properties", msg);
}


void MainWindow::switchToIconView()
{
    //this Set Model to "Name Only"
    listModel->setListMode(false);

    //configure List View for Icons (Grid)
    listView->setViewMode(QListView::IconMode);
    listView->setGridSize(QSize(110, 120)); // Box size
    listView->setIconSize(QSize(64, 64));   // Big Icons
    listView->setResizeMode(QListView::Adjust);
    listView->setWordWrap(true);
}

void MainWindow::switchToListView()
{
    //set Model to "Details Mode"
    listModel->setListMode(true);

    //configure List View for Vertical List
    listView->setViewMode(QListView::ListMode);
    listView->setGridSize(QSize());         // Reset grid (Auto height)
    listView->setIconSize(QSize(32, 32));   // Smaller Icons for list
    listView->setResizeMode(QListView::Adjust);
    listView->setWordWrap(false);           // No wrapping in list
}

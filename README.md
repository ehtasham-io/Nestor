# Nestor

> A Windows file explorer built entirely from scratch in C++ and Qt 6.  
> No `QFileSystemModel`. No shortcuts. Every tree, sort, and search is hand-written.

![C++](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-6.10-41CD52?style=flat-square&logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.19+-064F8C?style=flat-square&logo=cmake&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?style=flat-square&logo=windows&logoColor=white)

---

## What This Is

Most Qt tutorials hand you `QFileSystemModel` — a black box that handles everything for you.

Nestor uses none of it.

The entire data layer is written from scratch. The directory tree is a custom n-ary structure built by recursive DFS traversal. The file list is sorted with merge sort and searched with a two-phase hybrid approach — hash map for exact matches, linear scan for partial. Navigation runs on two stacks. Recent files use a FIFO queue.

This project was built to implement data structures — not consume them.

**1,196 lines of source code** across 10 files, zero borrowed models.

---

## Features

**Views**
- Icon View — 64×64 file icons in a responsive grid with word wrap
- List View — detailed mode showing name, size, type, and last modified date
- Toggle between both from the View menu; mode persists as you navigate

**Navigation**
- Back and Forward buttons powered by dual `QStack<QString>` — exactly like a browser
- Directory tree on the left for jumping directly to any folder
- Double-click folders in the content panel to navigate in

**Search**
- Type a filename and press Enter
- Exact match: O(1) lookup via `QHash` index
- Partial match: linear scan fallback for substrings
- Highlights the result and scrolls to it automatically

**Sort**
- By filename — case-insensitive lexicographic order
- By file size — true recursive size for folders, not just metadata

**File Operations** (right-click context menu)
- Copy / Cut / Paste
- Duplicate — creates a `_Copy` of any file or folder
- Rename — inline dialog, validates and reloads
- Delete — with confirmation prompt, handles folders recursively
- New Folder — prompts for name, creates and reloads

**Info**
- Hover tooltip — name, real size, file type
- Properties dialog — full metadata: size (auto KB/MB), full path, created, modified
- Recent files — last 5 opened files in the menu bar, FIFO queue

**UI**
- VSCode-inspired dark theme: `#1E1E1E` content, `#2D2D30` sidebar, `#00C6FF` accent
- Custom blue-tinted folder icons rendered via `QPainter` compositing
- Smooth scrollbars, hover states, and gradient selection highlights

---

## Architecture

```
MainWindow
│
├── QTreeView ─────── FileSystemModel ─────── FileNode
│                     QAbstractItemModel       n-ary tree
│                     (hand-written)           built by recursive DFS
│
├── QListView ─────── FileListModel
│                     QAbstractListModel
│                     (hand-written)
│                     ├── QVector<QFileInfo>      file data
│                     ├── QHash<QString, int>     search index (hash map)
│                     ├── mergeSort()             O(n log n)
│                     └── findFileIndex()         hybrid search
│
├── QStack<QString>  backStack     ─┐
├── QStack<QString>  forwardStack  ─┴── back / forward navigation
│
├── QQueue<QString>  recentFilesQueue ── recent files history (max 5)
│
└── QString  clipboardPath    ─┐
    bool     isCutOperation   ─┴── clipboard state
```

**Source file breakdown**

| File | Lines | Role |
|------|------:|------|
| `mainwindow.h / .cpp` | 736 | Wires everything — layout, navigation, file ops, theme, toolbar |
| `filelistmodel.h / .cpp` | 237 | File list model — display, merge sort, hash map, hybrid search |
| `filesystemmodel.h / .cpp` | 134 | Tree model — wraps `FileNode`, implements Qt model interface |
| `filenode.h / .cpp` | 79 | N-ary tree node — name, isDirectory, parent pointer, children list |
| `main.cpp` | 10 | Entry point |
| **Total** | **1,196** | |

---

## Data Structures & Algorithms

### N-ary Tree — `FileNode`

Each node stores its name, a `isDirectory` flag, a raw pointer to its parent, and a `QList<FileNode*>` of children. The destructor calls `qDeleteAll(m_children)` — memory cascades down the tree automatically. The root node represents the drive being browsed (`C:/`).

### Depth-First Search — `FileSystemModel::setupModelData`

Called once on `setRootPath()`. Recursively walks the filesystem, creating a `FileNode` for every entry it finds. Directories trigger recursive calls; files are leaf nodes with no children.

```
setupModelData(path, parentNode):
  for each entry in QDir(path):
    child = new FileNode(entry.name, entry.isDir, parentNode)
    parentNode.appendChild(child)
    if child.isDirectory():
      setupModelData(entry.absolutePath, child)    ← recurse
```

### Merge Sort — `FileListModel::mergeSort`

Classic divide-and-conquer implementation. Splits the `QVector<QFileInfo>` at the midpoint, recurses on both halves, then merges them in sorted order. Two sort modes share the same infrastructure — only the `compare()` function differs.

```
mergeSort(list):
  if list.size <= 1: return
  left  = list[0 .. mid]
  right = list[mid .. end]
  mergeSort(left)
  mergeSort(right)
  merge(left, right, list)

compare(a, b):
  ByName → a.fileName < b.fileName   (case-insensitive)
  BySize → a.size < b.size           (numeric)
```

**Complexity:** O(n log n) time — O(n) auxiliary space.

### Hybrid Search — `FileListModel::findFileIndex`

Two-phase approach designed to handle both exact and fuzzy queries efficiently:

**Phase 1 — Hash map (O(1) average):** `m_fileIndexMap` maps every lowercased filename to its index in `m_fileList`. Rebuilt on every `setFileList()` call. Exact matches return immediately.

**Phase 2 — Linear scan (O(n)):** If the hash map misses, scans `m_fileList` for any entry whose name *contains* the query as a substring. Returns the first hit. Handles partial names, extensions, and typo-adjacent queries.

### Dual Stack Navigation — `MainWindow`

Two `QStack<QString>` objects replicate browser history mechanics:

| Action | backStack | forwardStack |
|--------|-----------|--------------|
| Navigate to folder | push current path | clear |
| Back | pop → load | push current path |
| Forward | push current path | pop → load |

Toolbar buttons call `setEnabled()` after every stack operation — they're never clickable when empty.

### FIFO Queue — `MainWindow::recentFilesQueue`

A `QQueue<QString>` holds the filenames of the last 5 opened files. On every file open: check for duplicates, `enqueue` the filename, `dequeue` the oldest if size exceeds 5. The Recent Files menu rebuilds from the queue on every update.

### Recursive Size Calculation — `getRecursiveFolderSize`

Folders report size `0` from `QFileInfo::size()` — the OS doesn't track it. This function DFS-walks the entire subtree, accumulating `fileInfo.size()` from every file it reaches. Used in three places: list view display, hover tooltips, and the Properties dialog.

---

## Full Complexity Reference

| Concept | Location | Time | Space |
|---------|----------|------|-------|
| N-ary Tree build | `FileSystemModel::setupModelData` | O(n) | O(n) |
| Tree node access | `FileNode::child(row)` | O(1) | O(1) |
| File list sort | `FileListModel::mergeSort` | O(n log n) | O(n) |
| Exact search | `FileListModel::findFileIndex` phase 1 | O(1) avg | O(n) |
| Partial search | `FileListModel::findFileIndex` phase 2 | O(n) | O(1) |
| Navigation push/pop | `MainWindow` stacks | O(1) | O(n) |
| Queue enqueue/dequeue | `MainWindow::recentFilesQueue` | O(1) | O(1) |
| Folder size calc | `getRecursiveFolderSize` | O(n) | O(d) depth |

---

## Tech Stack

| Component | Choice |
|-----------|--------|
| Language | C++17 |
| Framework | Qt 6.10 |
| Build System | CMake 3.19+ |
| Compiler | MinGW 64-bit |
| Platform | Windows |
| IDE | Qt Creator |

---

## Project Structure

```
nextor/
├── CMakeLists.txt          build configuration
├── main.cpp                entry point (10 lines)
├── mainwindow.h            MainWindow class — all member declarations
├── mainwindow.cpp          UI logic, navigation, file operations, theme
├── mainwindow.ui           Qt Designer layout file
├── filenode.h              FileNode class declaration
├── filenode.cpp            n-ary tree node implementation
├── filesystemmodel.h       FileSystemModel declaration
├── filesystemmodel.cpp     custom QAbstractItemModel — tree view data
├── filelistmodel.h         FileListModel declaration
└── filelistmodel.cpp       custom QAbstractListModel — sort, search, display
```

---

## How to Build

**Requirements**
- [Qt 6.5+](https://www.qt.io/download)
- CMake 3.19+
- MinGW 64-bit or MSVC

**Clone and build**

```bash
git clone https://github.com/ehtasham-io/nextor.git
cd nextor
cmake -B build
cmake --build build
./build/Nextor.exe
```

Or open the folder in **Qt Creator** → Configure → Run.

---

## Course Context

Built for the *Data Structures & Algorithms* course at  
**University of Engineering & Technology (UET) Lahore** — Narowal Campus, 2025.

---

## Author

**Muhammad Ehtasham Ali**  
BS Computer Science — UET Lahore

[LinkedIn](https://linkedin.com/in/m-ehtasham-ali) · [GitHub](https://github.com/ehtasham-io)

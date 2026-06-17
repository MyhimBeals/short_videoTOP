# Short Video Ranking Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Create a visual short video ranking system with raw C++ Custom Max-Heap & HashTable, and a beautiful Qt 6 dark-themed interface showing heap tree and hash collision chain graphs.

**Architecture:**
The application separates the bottom-up data structure calculations from the GUI presentation layer.
- `HashTable` and `MaxHeap` manage raw video node insertion, dynamic heat updating, and dynamic coefficient indexing.
- `HeapVisualWidget` & `HashVisualWidget` draw interactive tree layouts and bucket-link graphs.
- `MainWindow` manages simulation timing, coefficient adjustments, and rank lists.

**Architecture Diagram:**
```mermaid
graph TD
    subgraph "Data Structure Tier"
        DS_Hash[HashTable] <-->|heapIndex| DS_Heap[MaxHeap]
    end
    subgraph "Visual GUI Tier"
        UI_Main[MainWindow] -->|Timer/Input| DS_Hash
        UI_Main -->|Timer/Input| DS_Heap
        UI_Main --> UI_List[QTableWidget Rank List]
        UI_Main --> UI_HeapDraw[HeapVisualWidget]
        UI_Main --> UI_HashDraw[HashVisualWidget]
    end
```

**Tech Stack:** C++17, Qt 6.10.1 (MinGW), CMake 3.30.5, Ninja

---

### Task 1: Project Setup and CMake Configuration

**Files:**
- Create: `[CMakeLists.txt](file:///d:/short_videoTOP/CMakeLists.txt)`
- Create: `[main.cpp](file:///d:/short_videoTOP/main.cpp)`

- [ ] **Step 1: Create CMakeLists.txt**
  Write CMake config that resolves Qt 6 Widgets and links everything properly.
  ```cmake
  cmake_minimum_required(VERSION 3.16)
  project(ShortVideoRanking LANGUAGES CXX)

  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)

  set(CMAKE_AUTOMOC ON)
  set(CMAKE_AUTOUIC ON)
  set(CMAKE_AUTORCC ON)

  find_package(Qt6 REQUIRED COMPONENTS Widgets Gui Core)

  # Core source files
  add_executable(ShortVideoRanking
      main.cpp
      data_structures.cpp
      data_structures.h
      visual_widgets.cpp
      visual_widgets.h
      mainwindow.cpp
      mainwindow.h
  )

  target_link_libraries(ShortVideoRanking PRIVATE Qt6::Widgets Qt6::Gui Qt6::Core)
  ```

- [ ] **Step 2: Create a minimal main.cpp**
  ```cpp
  #include <QApplication>
  #include "mainwindow.h"

  int main(int argc, char *argv[]) {
      QApplication a(argc, argv);
      MainWindow w;
      w.show();
      return a.exec();
  }
  ```

- [ ] **Step 3: Create stub mainwindow.h and mainwindow.cpp**
  Create minimal mainWindow files so the initial project builds successfully.
  * `mainwindow.h`:
  ```cpp
  #ifndef MAINWINDOW_H
  #define MAINWINDOW_H
  #include <QMainWindow>
  class MainWindow : public QMainWindow {
      Q_OBJECT
  public:
      MainWindow(QWidget *parent = nullptr);
      ~MainWindow();
  };
  #endif
  ```
  * `mainwindow.cpp`:
  ```cpp
  #include "mainwindow.h"
  MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
      setWindowTitle("短视频热度排行榜系统");
      resize(1200, 800);
  }
  MainWindow::~MainWindow() {}
  ```

- [ ] **Step 4: Create blank data_structures.h/cpp and visual_widgets.h/cpp**
  Create placeholder headers and cpp files to let CMake link successfully.

- [ ] **Step 5: Run CMake configure and initial compile**
  Run: `D:\Qt70\Tools\CMake_64\bin\cmake.exe -DCMAKE_PREFIX_PATH="D:/Qt70/6.10.1/mingw_64" -G "Ninja" -DCMAKE_C_COMPILER="D:/Qt70/Tools/mingw1310_64/bin/gcc.exe" -DCMAKE_CXX_COMPILER="D:/Qt70/Tools/mingw1310_64/bin/g++.exe" -DCMAKE_MAKE_PROGRAM="D:/Qt70/Tools/Ninja/ninja.exe" .`
  Expected: CMake finishes with configuration done.
  Run: `D:\Qt70\Tools\Ninja\ninja.exe`
  Expected: Builds successful, producing `ShortVideoRanking.exe`.

- [ ] **Step 6: Commit**
  ```bash
  git add CMakeLists.txt main.cpp mainwindow.h mainwindow.cpp data_structures.h data_structures.cpp visual_widgets.h visual_widgets.cpp
  git commit -m "chore: initial project setup with CMake and Qt6 Window stub"
  ```

---

### Task 2: Implement Low-Level Custom HashTable

**Files:**
- Modify: `[data_structures.h](file:///d:/short_videoTOP/data_structures.h)`
- Modify: `[data_structures.cpp](file:///d:/short_videoTOP/data_structures.cpp)`

- [ ] **Step 1: Write structure declarations and HashTable class**
  Open `data_structures.h` and implement the structure definitions of `VideoMetrics`, `HashNode` and class `HashTable` as defined in the spec.

- [ ] **Step 2: Implement HashTable methods**
  Write all methods including hash hashing, insertion (using head insertion for collisions), and lookup in `data_structures.cpp`.

- [ ] **Step 3: Implement validation test logic in a temp test executable or run within main**
  Let's add a test function to verify collision counting and correct item retrieval.
  Add this debug function in `main.cpp` before running QApplication to verify custom hash functionality:
  ```cpp
  // Add this inside main.cpp for test:
  void testHashTable() {
      HashTable ht;
      VideoMetrics m1 = {100, 10, 5, 0.8};
      ht.insert(12345, m1, 45.6);
      HashNode* node = ht.search(12345);
      Q_ASSERT(node != nullptr);
      Q_ASSERT(node->heat == 45.6);
      std::cout << "HashTable verification passed." << std::endl;
  }
  ```
  Run: compile and execute `ShortVideoRanking.exe`.
  Expected: Verification prints or asserts successfully.

- [ ] **Step 4: Commit**
  ```bash
  git add data_structures.h data_structures.cpp main.cpp
  git commit -m "feat: implement custom Chaining HashTable with collision counts"
  ```

---

### Task 3: Implement Custom MaxHeap with Dual Binding

**Files:**
- Modify: `[data_structures.h](file:///d:/short_videoTOP/data_structures.h)`
- Modify: `[data_structures.cpp](file:///d:/short_videoTOP/data_structures.cpp)`

- [ ] **Step 1: Write HeapNode structure and MaxHeap class**
  Complete the class definition in `data_structures.h` containing array `nodes[100]` and methods: `swapNodes`, `heapifyUp`, `heapifyDown`, `findMinLeafIndex`, and `updateOrInsert`.

- [ ] **Step 2: Implement MaxHeap logic**
  Implement the heap indexing, swap mapping, min leaf node retrieval, and insertion/replacement algorithms in `data_structures.cpp`. Ensure swapping updates `heapIndex` in HashTable's nodes!

- [ ] **Step 3: Add verification tests**
  Add verification test logic inside `main.cpp` to verify heap properties:
  - Insert 5 nodes: heat values [10, 50, 30, 20, 40].
  - Verify heap root is 50.
  - Modify heat of 10 to 60.
  - Verify heap root updates to 60.
  - Verify HashNode indices remain aligned.
  Run compiler and execute.
  Expected: All asserts pass.

- [ ] **Step 4: Commit**
  ```bash
  git add data_structures.h data_structures.cpp main.cpp
  git commit -m "feat: implement MaxHeap with hash index tracking and heapify adjustments"
  ```

---

### Task 4: Implement Heap and Hash Visual Widgets

**Files:**
- Modify: `[visual_widgets.h](file:///d:/short_videoTOP/visual_widgets.h)`
- Modify: `[visual_widgets.cpp](file:///d:/short_videoTOP/visual_widgets.cpp)`

- [ ] **Step 1: Design HeapVisualWidget**
  Inherit `QWidget`, define `paintEvent` to paint the heap tree:
  - Coordinate calculations: Level width = parent width / 2.
  - Paint connections first, then paint circular nodes containing ID and Heat.
  - Highlight root (Golden border) and leaf minimum (Red pulsing border).
  ```cpp
  #ifndef VISUAL_WIDGETS_H
  #define VISUAL_WIDGETS_H
  #include <QWidget>
  #include "data_structures.h"

  class HeapVisualWidget : public QWidget {
      Q_OBJECT
  public:
      explicit HeapVisualWidget(QWidget *parent = nullptr);
      void updateData(const HeapNode* nodes, int size, int minLeafIdx);
  protected:
      void paintEvent(QPaintEvent *event) override;
  private:
      HeapNode m_nodes[100];
      int m_size;
      int m_minLeafIdx;
  };
  #endif
  ```

- [ ] **Step 2: Design HashVisualWidget**
  Inherit `QWidget`. Renders first non-empty buckets as vertically stacked slots.
  Draw horizontal chains with arrows connecting list nodes (`HashNode`).
  Draw bucket stats text (collision count, total count).
  ```cpp
  class HashVisualWidget : public QWidget {
      Q_OBJECT
  public:
      explicit HashVisualWidget(QWidget *parent = nullptr);
      void updateData(HashTable* hashTable);
  protected:
      void paintEvent(QPaintEvent *event) override;
  private:
      HashTable* m_hashTable;
  };
  ```

- [ ] **Step 3: Implement Visual Widgets code**
  Implement drawing calculations in `visual_widgets.cpp`. Include scroll area support if needed, or scale layouts cleanly.
  - Use `QPainter` for styling. Use dark gray backgrounds, clean circle nodes, anti-aliased lines.

- [ ] **Step 4: Commit**
  ```bash
  git add visual_widgets.h visual_widgets.cpp
  git commit -m "feat: add HeapVisualWidget and HashVisualWidget custom render components"
  ```

---

### Task 5: Build MainWindow Interface Layout

**Files:**
- Modify: `[mainwindow.h](file:///d:/short_videoTOP/mainwindow.h)`
- Modify: `[mainwindow.cpp](file:///d:/short_videoTOP/mainwindow.cpp)`

- [ ] **Step 1: Define MainWindow components**
  Modify `mainwindow.h` to declare widgets:
  - Custom data structures: `HashTable m_hashTable`, `MaxHeap m_maxHeap`.
  - Coefficient weights: `double w_play = 0.4`, `double w_like = 0.3`, `double w_share = 0.2`, `double w_finish = 0.1`.
  - UI widgets: `QTableWidget* m_rankList`, `HeapVisualWidget* m_heapWidget`, `HashVisualWidget* m_hashWidget`.
  - Sliders for weights, Simulation buttons, QTimer for data simulation.

- [ ] **Step 2: Construct GUI Layout**
  Use `QHBoxLayout` and `QVBoxLayout` in `mainwindow.cpp` to arrange the layout:
  - Left column: Sliders (weights), Manual update forms (Play, Likes, etc.), Simulation on/off buttons, Rank table.
  - Right column: `QTabWidget` hosting the `HeapVisualWidget` and `HashVisualWidget`.
  - Style with a gorgeous Dark QSS (StyleSheet) to give it a clean developer look:
  ```cpp
  this->setStyleSheet(R"(
      QMainWindow { background-color: #1e1e24; }
      QWidget { color: #f0f0f5; font-family: 'Segoe UI', Arial; }
      QTableWidget { background-color: #26262b; gridline-color: #3f3f46; border: 1px solid #3f3f46; }
      QHeaderView::section { background-color: #2d2d30; color: #f0f0f5; padding: 4px; border: 1px solid #3f3f46; }
      QPushButton { background-color: #3b82f6; border-radius: 4px; padding: 6px 12px; font-weight: bold; }
      QPushButton:hover { background-color: #2563eb; }
      QLineEdit { background-color: #2d2d30; border: 1px solid #3f3f46; border-radius: 4px; padding: 4px; }
      QTabWidget::pane { border: 1px solid #3f3f46; background: #26262b; }
      QTabBar::tab { background: #2d2d30; padding: 8px 16px; border: 1px solid #3f3f46; border-bottom: none; }
      QTabBar::tab:selected { background: #26262b; }
  )");
  ```

- [ ] **Step 3: Commit**
  ```bash
  git add mainwindow.h mainwindow.cpp
  git commit -m "feat: complete MainWindow dark layout and widget bindings"
  ```

---

### Task 6: Implement Ranking, Simulation, and Dynamic Coefficient Calculations

**Files:**
- Modify: `[mainwindow.h](file:///d:/short_videoTOP/mainwindow.h)`
- Modify: `[mainwindow.cpp](file:///d:/short_videoTOP/mainwindow.cpp)`

- [ ] **Step 1: Write Coefficient update and recalculation methods**
  Whenever coefficients change:
  - Recalculate heat values for all elements in HashTable.
  - Clear heap and re-insert all elements to reconstruct TOP100.
  - Update layout views.

- [ ] **Step 2: Implement Simulator generator**
  - Configure `QTimer` (e.g., triggering every 200ms).
  - On timer timeout, randomly choose to update 5 existing videos or generate 1 new video.
  - Increment interactions (likes, shares, plays, etc.).
  - Re-compute heat, update heap, and trigger UI widget redraws (`update()`).

- [ ] **Step 3: Compile and Test full flow**
  Clean and run build: `D:\Qt70\Tools\Ninja\ninja.exe`
  Run program: `./ShortVideoRanking.exe`
  - Adjust sliders, check if ranking updates.
  - Turn on Simulator, verify ranking and visualization widgets update in real-time.
  - Check Hash stats panel and minimum leaf nodes highlights.

- [ ] **Step 4: Commit**
  ```bash
  git add mainwindow.h mainwindow.cpp
  git commit -m "feat: implement dynamic ranking updates, live simulators, and UI refreshes"
  ```

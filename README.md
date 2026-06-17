# Short Video Top 100 Ranking & Visualization System
# 短视频热度排行榜与数据结构可视化系统

[![Qt](https://img.shields.io/badge/Qt-6.0%2B-41CD52.svg)](https://www.qt.io/)
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C.svg)](https://cmake.org/)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

本项目是一款专为**数据结构课程设计**打造的**短视频热度排行榜系统**。系统基于 **C++ 17** 与 **Qt 6** 开发，融合了**拉链法哈希表（HashTable）**与**最大堆（MaxHeap）**的高效数据结构设计，并手绘实现了底层算法运行的**动态可视化界面**。

通过该系统，用户可以直观地观察到海量短视频在高频更新下，排行榜底层堆调整与哈希冲突的变化过程。

---

## 🌟 核心特色与设计痛点

### 1. 经典工业级排行榜架构（HashTable + MaxHeap）
在海量短视频流媒体场景下，排行榜的实时维护面临两大技术挑战：
* **快速检索与修改**：用户会随时对任意视频进行播放、点赞或分享，系统必须在 $O(1)$ 时间内找到该视频并更新其指标。
* **高效 Top-K 过滤**：视频数量极其庞大（百万级），但前端只需要展示前 100 名。如果每次更新都进行全局排序，复杂度高达 $O(N \log N)$，性能将崩溃。

**解决方案：**
* **哈希表** 存储全量视频数据（本系统采用**链地址法/拉链法**解决哈希冲突，桶大小设为质数 `31`）。
* **最大堆** 维护热度排名前 100 的视频，提供快速的 Top-100 筛选与调整能力。
* **双向索引映射（关键点）**：哈希表中的节点 `HashNode` 维护着一个 `heapIndex` 字段。
  - 当视频热度发生变化时，如果它已经在堆中（`heapIndex != -1`），可根据索引在 $O(\log K)$ 复杂度内进行**原地堆调整**（上浮或下沉）。
  - 如果视频不在堆中，只需与堆中热度最低的叶子节点（通过 `findMinLeafIndex()` 在 $O(1)$ 或 $O(K)$ 找出）对比。若新视频热度更高，则**直接替换**并进行 $O(\log K)$ 的下沉调整。
  - 完美规避了全量排序，实现了极高的实时响应速度。

### 2. 纯手绘动态数据结构可视化（QPainter）
系统没有使用任何现成的图表库，而是通过继承 `QWidget` 并重写 `paintEvent`，使用 `QPainter` 逐像素手绘了底层数据结构：
* **最大堆二叉树树状图**：完整绘制二叉完全树（展示前 31 个节点）。支持**上浮（Heapify Up）、下沉（Heapify Down）、交换（Swap）、替换（Replace）**的**平滑过渡动画**。
* **哈希表拉链图**：展示哈希表所有非空桶及其拉链单链表，用不同颜色清晰标示视频节点“是否在排行榜堆中”，并实时统计哈希冲突次数。

### 3. 精美的现代极简亮色主题（Slate Blue）
界面经过专业 QSS 样式重构，摆脱了传统课程设计粗糙的拼凑感：
* 采用现代的 **Slate 蓝灰白** 极简设计，搭配 Segoe UI 与微软雅黑字体。
* 使用亮色微阴影、浅灰色日志控制台及高对比度的彩色 HTML 日志回显。
* 可视化节点拥有精致的渐变色填充、描边与高对比度文本。

---

## 🛠️ 功能模块

1. **热度公式动态配置**：通过滑动条可动态调节播放量（`Play`）、点赞数（`Like`）、分享数（`Share`）和完播率（`Finish`）的权重（四者之和归一化为 `100%`），权重改变时系统自动重算全量数据并重构堆。
2. **手动录入与更新**：支持手动录入特定 6 位视频 ID 的互动指标，计算热度并加入系统。
3. **高频互动模拟器**：支持一键开启自动模拟，定时（2秒）高频产生视频互动事件，模拟海量数据冲击榜单并演示动态调整动画。
4. **实时算法运行日志**：以颜色区分输出 `SYSTEM`（系统事件）、`HASH`（哈希冲突事件）、`HEAP`（堆交换/替换调整）等底层信息，包含精确到毫秒的时间戳。

---

## 📂 项目结构

```text
ShortVideoRanking/
├── CMakeLists.txt              # CMake 构建文件
├── main.cpp                    # 入口函数，包含命令行自动化测试
├── mainwindow.h / .cpp         # 主窗口界面及核心业务逻辑
├── data_structures.h / .cpp   # 底层 HashTable 与 MaxHeap 实现
├── visual_widgets.h / .cpp     # 堆二叉树、哈希拉链纯手绘可视化组件
├── docs/                       # 项目设计文档
└── styles/                     # QSS 样式及资源
```

---

## 🚀 编译与运行指南

### 1. 前置依赖
* **编译器**：支持 **C++17** 的编译器（MSVC 2019+ / GCC 9+ / Clang 10+）
* **构建工具**：**CMake 3.16+**
* **开发框架**：**Qt 6.0+** (需安装 `Widgets`, `Gui`, `Core` 组件)

### 2. 构建步骤

#### 命令行构建 (Linux / macOS / MinGW / MSVC CLI)
打开终端，进入项目根目录，依次执行：
```bash
# 创建并进入构建目录
mkdir build
cd build

# 配置 CMake (请确保 Qt6 的 CMake 路径已加入环境变量，或使用 -DCMAKE_PREFIX_PATH 指定)
cmake ..

# 编译项目
cmake --build . --config Release
```

#### 使用 Qt Creator 构建
1. 打开 Qt Creator。
2. 选择“打开项目”，并选中根目录下的 `CMakeLists.txt`。
3. 配置好 Kit（选择 Qt 6.x 版本）。
4. 点击左下角的 **构建 (Build)** 和 **运行 (Run)** 即可。

---

## 🧪 自动化测试验证

本项目不仅是一个 GUI 程序，还内置了完善的**底层核心数据结构自动化测试**。在推送到 GitHub 或进行代码评审前，可直接在命令行运行测试：

```bash
# 运行程序并附加 --test 参数
./ShortVideoRanking --test
```

若底层算法及逻辑工作正常，控制台将输出以下通过信息：
```text
HashTable verification passed.
MaxHeap verification passed.
```

---

## 💡 技术实现细节

### 热度计算公式
$$\text{Heat} = W_{play} \times \text{PlayCount} + W_{like} \times \text{LikeCount} + W_{share} \times \text{ShareCount} + W_{finish} \times \text{CompletionRate} \times 100$$
*(其中权重 $W_{play} + W_{like} + W_{share} + W_{finish} = 1.0$)*

### 堆调整与哈希联动逻辑
```mermaid
graph TD
    A[收到视频互动数据] --> B{哈希表中是否存在该视频ID?}
    B -- 存在 --> C[更新指标, 重新计算热度]
    B -- 不存在 --> D[插入哈希表, 计算初始热度]
    
    C --> E{当前该视频在堆中吗? heapIndex != -1}
    E -- 在堆中 --> F[通过 heapIndex 原地更新热度]
    F --> G[向上 heapifyUp 或向下 heapifyDown 调整]
    
    E -- 不在堆中 --> H[与堆中热度最低的叶子节点对比]
    D --> H
    
    H --> I{新热度 > 堆中最小热度?}
    I -- 是 --> J[用新视频替换该叶子节点]
    J --> K[将旧视频 heapIndex 置为 -1, 新视频置为对应索引]
    K --> L[向上 heapifyUp 或向下 heapifyDown 调整]
    I -- 否 --> M[只更新哈希表, 堆不作变动]
    
    G --> N[刷新 UI 表格与可视化组件]
    L --> N
    M --> N
```

---

## 📝 许可证

本项目基于 [MIT License](LICENSE) 开源。

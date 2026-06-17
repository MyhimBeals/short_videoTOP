# 短视频热度排行榜系统设计规格说明书

本设计方案旨在为数据结构课程设计提供一个**既兼顾底层原理实现、又具备现代化精美可视化界面**的“短视频热度排行榜系统”。

## 1. 需求分析与约束

1. **底层实现约束**：不得使用 STL 容器（如 `std::vector`、`std::unordered_map` 等）或现成的堆算法（如 `std::make_heap` 等）。必须从底层指针与数组操作开始手写哈希表（拉链法解决冲突）与最大堆。
2. **容量与性能**：
   - 全量视频量级：支持数万个视频的哈希存储与快速 $O(1)$ 查找。
   - 排行榜维护：使用大小为 100 的最大堆实时维护 TOP100 视频。
   - 互动频次：每分钟产生 1000+ 次随机互动（点赞/分享/完播等），要求界面和底层数据结构支持平滑的实时动态更新。
3. **可视化要求**：
   - 排行榜列表：直观展示前 100 名视频，且在热度变化时支持高亮或平滑刷新。
   - 最大堆可视化：绘制最大堆对应的二叉树结构，标出根节点与叶子节点中的最小值。
   - 哈希表可视化：展示哈希表桶数组（Buckets）及冲突链表（Chains），显示哈希冲突统计（冲突率、最长链等）。
   - 动态交互：支持动态调整热度公式系数，手动录入/更新，以及一键启动“模拟真实互动数据流”。

---

## 2. 核心数据结构设计 (底层面)

为了符合课程设计的底层要求，系统由底层数据结构和上层 GUI 渲染层分离设计。

### 2.1 数据结构定义 (data_structures.h)
```cpp
#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

struct VideoMetrics {
    int playCount;          // 播放量
    int likeCount;          // 点赞数
    int shareCount;         // 分享数
    double completionRate;  // 完播率 (0.0 到 1.0)
};

struct HeapNode {
    int videoId;            // 视频ID
    double heat;            // 热度值 (缓存值，避免重复计算)
    VideoMetrics metrics;   // 详细指标
};

struct HashNode {
    int videoId;
    double heat;
    VideoMetrics metrics;
    int heapIndex;          // 该视频在最大堆中的下标索引，不在堆中则为 -1
    HashNode* next;

    HashNode(int id, double h, VideoMetrics m) 
        : videoId(id), heat(h), metrics(m), heapIndex(-1), next(nullptr) {}
};

class HashTable {
public:
    static const int BUCKET_SIZE = 9973; // 质数，减少哈希冲突
    HashNode* buckets[BUCKET_SIZE];
    int totalCount;
    int collisionCount;

    HashTable();
    ~HashTable();

    int hash(int videoId) const { return videoId % BUCKET_SIZE; }
    void insert(int videoId, const VideoMetrics& metrics, double heat);
    HashNode* search(int videoId) const;
    void clear();
};

class MaxHeap {
public:
    static const int MAX_SIZE = 100;
    HeapNode nodes[MAX_SIZE];
    int currentSize;

    MaxHeap();

    void swapNodes(HashTable& hashTable, int i, int j);
    void heapifyUp(HashTable& hashTable, int index);
    void heapifyDown(HashTable& hashTable, int index);
    
    // 返回堆中热度最小值所在的叶子节点索引
    int findMinLeafIndex() const;

    // 当视频数据更新时，由控制器调用，用于维护堆的完整性和TOP100排名
    void updateOrInsert(HashTable& hashTable, int videoId, const VideoMetrics& metrics, double heat);
    void clear();
};

#endif // DATA_STRUCTURES_H
```

### 2.2 双向绑定核心算法 (data_structures.cpp)
```cpp
#include "data_structures.h"

// HashTable 实现
HashTable::HashTable() : totalCount(0), collisionCount(0) {
    for (int i = 0; i < BUCKET_SIZE; ++i) {
        buckets[i] = nullptr;
    }
}

HashTable::~HashTable() {
    clear();
}

void HashTable::clear() {
    for (int i = 0; i < BUCKET_SIZE; ++i) {
        HashNode* curr = buckets[i];
        while (curr != nullptr) {
            HashNode* temp = curr;
            curr = curr->next;
            delete temp;
        }
        buckets[i] = nullptr;
    }
    totalCount = 0;
    collisionCount = 0;
}

void HashTable::insert(int videoId, const VideoMetrics& metrics, double heat) {
    int idx = hash(videoId);
    HashNode* newNode = new HashNode(videoId, heat, metrics);
    
    if (buckets[idx] == nullptr) {
        buckets[idx] = newNode;
    } else {
        // 发生碰撞，使用头插法插入链表
        newNode->next = buckets[idx];
        buckets[idx] = newNode;
        collisionCount++;
    }
    totalCount++;
}

HashNode* HashTable::search(int videoId) const {
    int idx = hash(videoId);
    HashNode* curr = buckets[idx];
    while (curr != nullptr) {
        if (curr->videoId == videoId) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

// MaxHeap 实现
MaxHeap::MaxHeap() : currentSize(0) {}

void MaxHeap::clear() {
    currentSize = 0;
}

void MaxHeap::swapNodes(HashTable& hashTable, int i, int j) {
    // 同步更新哈希表中对应的堆索引映射
    HashNode* nodeI = hashTable.search(nodes[i].videoId);
    HashNode* nodeJ = hashTable.search(nodes[j].videoId);
    
    if (nodeI) nodeI->heapIndex = j;
    if (nodeJ) nodeJ->heapIndex = i;
    
    // 交换数组元素
    HeapNode temp = nodes[i];
    nodes[i] = nodes[j];
    nodes[j] = temp;
}

void MaxHeap::heapifyUp(HashTable& hashTable, int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (nodes[index].heat > nodes[parent].heat) {
            swapNodes(hashTable, index, parent);
            index = parent;
        } else {
            break;
        }
    }
}

void MaxHeap::heapifyDown(HashTable& hashTable, int index) {
    while (2 * index + 1 < currentSize) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int largest = index;
        
        if (nodes[left].heat > nodes[largest].heat) {
            largest = left;
        }
        if (right < currentSize && nodes[right].heat > nodes[largest].heat) {
            largest = right;
        }
        
        if (largest != index) {
            swapNodes(hashTable, index, largest);
            index = largest;
        } else {
            break;
        }
    }
}

int MaxHeap::findMinLeafIndex() const {
    if (currentSize == 0) return -1;
    int minIdx = currentSize / 2; // 第一个叶子节点
    double minHeat = nodes[minIdx].heat;
    for (int i = minIdx + 1; i < currentSize; ++i) {
        if (nodes[i].heat < minHeat) {
            minHeat = nodes[i].heat;
            minIdx = i;
        }
    }
    return minIdx;
}

void MaxHeap::updateOrInsert(HashTable& hashTable, int videoId, const VideoMetrics& metrics, double heat) {
    HashNode* hashNode = hashTable.search(videoId);
    
    if (hashNode == nullptr) {
        // 全量数据中还不存在该视频，插入哈希表
        hashTable.insert(videoId, metrics, heat);
        hashNode = hashTable.search(videoId);
    } else {
        // 已存在视频，更新其数据
        hashNode->metrics = metrics;
        hashNode->heat = heat;
    }
    
    // 开始调整堆
    if (hashNode->heapIndex != -1) {
        // 该视频已经在堆中，更新堆节点的值并重新调整
        int idx = hashNode->heapIndex;
        double oldHeat = nodes[idx].heat;
        nodes[idx].heat = heat;
        nodes[idx].metrics = metrics;
        
        if (heat > oldHeat) {
            heapifyUp(hashTable, idx);
        } else if (heat < oldHeat) {
            heapifyDown(hashTable, idx);
        }
    } else {
        // 该视频不在堆中
        if (currentSize < MAX_SIZE) {
            // 堆未满，直接插入尾部并向上调整
            int idx = currentSize;
            nodes[idx].videoId = videoId;
            nodes[idx].heat = heat;
            nodes[idx].metrics = metrics;
            
            hashNode->heapIndex = idx;
            currentSize++;
            heapifyUp(hashTable, idx);
        } else {
            // 堆已满，找到堆中热度最低的节点
            int minLeafIdx = findMinLeafIndex();
            if (heat > nodes[minLeafIdx].heat) {
                // 替换掉最小热度的叶子节点
                int oldVideoId = nodes[minLeafIdx].videoId;
                HashNode* oldHashNode = hashTable.search(oldVideoId);
                if (oldHashNode) {
                    oldHashNode->heapIndex = -1; // 移出堆
                }
                
                nodes[minLeafIdx].videoId = videoId;
                nodes[minLeafIdx].heat = heat;
                nodes[minLeafIdx].metrics = metrics;
                hashNode->heapIndex = minLeafIdx;
                
                // 由于替换了叶子节点且新热度大于旧热度，需要向上和向下双向调整
                heapifyUp(hashTable, minLeafIdx);
                heapifyDown(hashTable, minLeafIdx);
            }
        }
    }
}
```

---

## 3. 可视化界面设计 (Qt 界面面)

界面采用现代化暗黑风格（Deep Dark Theme），配合 HSL 调色，确保高端视觉质感。主窗口采用左右分栏设计：

### 3.1 界面布局与模块

1. **左侧控制与排行栏**
   - **排行榜视图 (QTableWidget)**：展示排名前 100 的视频（ID、热度、播放量、点赞数、分享数、完播率）。热度变化的节点会闪烁高亮。
   - **参数设置面板**：滑动条/输入框动态调整热度公式的系数（默认：0.4, 0.3, 0.2, 0.1，且和必须为 1.0）。每次系数改变，系统将全量重新计算哈希表中的视频热度，并重建最大堆。
   - **互动模拟器**：提供“启动/停止实时互动模拟”按钮。开启后开启 Qt 定时器（`QTimer`），每秒随机生成几十次互动更新，动态刷新堆与哈希表。
   - **手动操作面板**：可手动输入视频 ID 并录入新互动数据，观察排行榜变动。

2. **右侧数据结构可视化栏 (QTabWidget)**
   - **标签页 1：最大堆树状图可视化**
     - 基于 `QGraphicsView` 绘制二叉完全树。
     - 每一个节点绘制为一个圆圈，内含“视频 ID”和“热度值”。
     - 连接线表示父子关系。
     - 用金色特殊高亮根节点（最大值），用淡红色闪烁标记当前最小值节点（即可能被替换的叶子节点）。
   - **标签页 2：哈希表冲突链表可视化**
     - 绘制一个垂直的列表，代表哈希桶数组。对于非空的桶，向右拉出链表节点框，展现拉链法处理冲突的真实结构。
     - 信息面板实时输出：当前全量视频数、哈希碰撞率、平均链长、最长冲突链等指标。

---

## 4. 编译与运行计划

项目将采用标准的 **CMake** 进行管理，配置 Qt 6 进行编译。由于环境已检测完毕，我们将使用本地配置的 `D:\Qt70` 工具链进行编译。

#include "data_structures.h"
#include <cstdio>

HashTable::HashTable() : totalCount(0), collisionCount(0), logCb(nullptr) {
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
        if (logCb) {
            char buf[256];
            snprintf(buf, sizeof(buf), "[哈希碰撞] 视频 ID:%d 与 视频 ID:%d 在桶 [%d] 碰撞，已通过链表解决", videoId, buckets[idx]->videoId, idx);
            logCb(buf);
        }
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
MaxHeap::MaxHeap() : currentSize(0), logCb(nullptr), stepCount(0) {
    for (int i = 0; i < MAX_SIZE; ++i) {
        nodes[i] = HeapNode();
    }
}

void MaxHeap::clear() {
    currentSize = 0;
}

void MaxHeap::swapNodes(HashTable& hashTable, int i, int j) {
    // 同步更新哈希表中对应的堆索引映射
    HashNode* nodeI = hashTable.search(nodes[i].videoId);
    HashNode* nodeJ = hashTable.search(nodes[j].videoId);
    
    if (nodeI) nodeI->heapIndex = j;
    if (nodeJ) nodeJ->heapIndex = i;
    
    // 录制步骤
    if (stepCount < MAX_STEPS) {
        steps[stepCount++] = HeapStep(HeapStep::SWAP, i, j, nodes[i].videoId, nodes[j].videoId, nodes[i].heat, nodes[j].heat);
    }
    
    if (logCb) {
        char buf[256];
        snprintf(buf, sizeof(buf), "  └─ [堆调整] 交换节点: 索引 [%d](视频:%d,热度:%.1f) <-> 索引 [%d](视频:%d,热度:%.1f)", i, nodes[i].videoId, nodes[i].heat, j, nodes[j].videoId, nodes[j].heat);
        logCb(buf);
    }
    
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
    clearSteps();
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
        if (stepCount < MAX_STEPS) {
            steps[stepCount++] = HeapStep(HeapStep::REPLACE, idx, -1, videoId, videoId, heat, oldHeat);
        }
        nodes[idx].heat = heat;
        nodes[idx].metrics = metrics;
        
        if (logCb) {
            char buf[256];
            snprintf(buf, sizeof(buf), "[堆更新] 已有视频 ID:%d 重新定位到堆索引 [%d] (新热度:%.1f, 旧热度:%.1f)", videoId, idx, heat, oldHeat);
            logCb(buf);
        }
        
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
            
            if (logCb) {
                char buf[256];
                snprintf(buf, sizeof(buf), "[堆插入] 堆未满，直接插入尾部: 索引 [%d](视频 ID:%d, 热度:%.1f)", idx, videoId, heat);
                logCb(buf);
            }
            
            heapifyUp(hashTable, idx);
        } else {
            // 堆已满，找到堆中热度最低的节点
            int minLeafIdx = findMinLeafIndex();
            if (heat > nodes[minLeafIdx].heat) {
                // 替换掉最小热度的叶子节点
                int oldVideoId = nodes[minLeafIdx].videoId;
                double oldHeat = nodes[minLeafIdx].heat;
                
                if (stepCount < MAX_STEPS) {
                    steps[stepCount++] = HeapStep(HeapStep::REPLACE, minLeafIdx, -1, videoId, oldVideoId, heat, oldHeat);
                }
                
                if (logCb) {
                    char buf[256];
                    snprintf(buf, sizeof(buf), "[堆叶子替换] 新视频 ID:%d(热度:%.1f) > 堆内最小叶子 ID:%d(热度:%.1f)，执行替换并双向调整", videoId, heat, oldVideoId, oldHeat);
                    logCb(buf);
                }
                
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

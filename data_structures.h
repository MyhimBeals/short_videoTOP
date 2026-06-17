#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

#include <functional>
#include <string>

using LogCallback = std::function<void(const std::string&)>;

struct HeapStep {
    enum Type { REPLACE, SWAP, NONE };
    Type type;
    int idxA;
    int idxB;
    int videoIdA;
    int videoIdB;
    double heatA;
    double heatB;

    HeapStep() : type(NONE), idxA(-1), idxB(-1), videoIdA(-1), videoIdB(-1), heatA(0.0), heatB(0.0) {}
    HeapStep(Type t, int a, int b, int vidA, int vidB, double hA, double hB)
        : type(t), idxA(a), idxB(b), videoIdA(vidA), videoIdB(vidB), heatA(hA), heatB(hB) {}
};

struct VideoMetrics {
    int playCount = 0;          // 播放量
    int likeCount = 0;          // 点赞数
    int shareCount = 0;         // 分享数
    double completionRate = 0.0;  // 完播率 (0.0 到 1.0)
};

struct HeapNode {
    int videoId = 0;            // 视频ID
    double heat = 0.0;            // 热度值 (缓存值，避免重复计算)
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
    static const int BUCKET_SIZE = 31; // 质数，减少哈希冲突
    HashNode* buckets[BUCKET_SIZE];
    int totalCount;
    int collisionCount;
    LogCallback logCb;

    HashTable();
    ~HashTable();

    int hash(int videoId) const { return videoId % BUCKET_SIZE; }
    void insert(int videoId, const VideoMetrics& metrics, double heat);
    HashNode* search(int videoId) const;
    void clear();
    void setLogCallback(LogCallback cb) { logCb = cb; }
};

class MaxHeap {
public:
    static const int MAX_SIZE = 100;
    HeapNode nodes[MAX_SIZE];
    int currentSize;
    LogCallback logCb;
    static const int MAX_STEPS = 64;
    HeapStep steps[MAX_STEPS];
    int stepCount;

    MaxHeap();

    void swapNodes(HashTable& hashTable, int i, int j);
    void heapifyUp(HashTable& hashTable, int index);
    void heapifyDown(HashTable& hashTable, int index);
    
    // 返回堆中热度最低的叶子节点索引
    int findMinLeafIndex() const;

    // 更新或插入热度数据，维护堆和TOP100榜单
    void updateOrInsert(HashTable& hashTable, int videoId, const VideoMetrics& metrics, double heat);
    void clear();
    void setLogCallback(LogCallback cb) { logCb = cb; }
    void clearSteps() { stepCount = 0; }
};

#endif // DATA_STRUCTURES_H

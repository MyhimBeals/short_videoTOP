#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

struct VideoMetrics {
    int playCount;          // 播放量
    int likeCount;          // 点赞数
    int shareCount;         // 分享数
    double completionRate;  // 完播率 (0.0 到 1.0)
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

#endif // DATA_STRUCTURES_H

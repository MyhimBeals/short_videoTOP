#include "data_structures.h"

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

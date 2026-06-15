#include <QApplication>
#include <iostream>
#include <cassert>
#include "mainwindow.h"
#include "data_structures.h"

void testHashTable() {
    HashTable ht;
    VideoMetrics m1 = {100, 10, 5, 0.8};
    ht.insert(12345, m1, 45.6);
    HashNode* node = ht.search(12345);
    assert(node != nullptr);
    assert(node->heat == 45.6);
    
    // Test collision
    VideoMetrics m2 = {200, 20, 10, 0.9};
    ht.insert(22318, m2, 90.0);
    assert(ht.collisionCount == 1);
    
    HashNode* node2 = ht.search(22318);
    assert(node2 != nullptr);
    assert(node2->heat == 90.0);
    
    std::cout << "HashTable verification passed." << std::endl;
}

void testMaxHeap() {
    HashTable ht;
    MaxHeap heap;
    
    VideoMetrics m = {100, 10, 5, 0.8};
    heap.updateOrInsert(ht, 1001, m, 10.0);
    heap.updateOrInsert(ht, 1002, m, 50.0);
    heap.updateOrInsert(ht, 1003, m, 30.0);
    heap.updateOrInsert(ht, 1004, m, 20.0);
    heap.updateOrInsert(ht, 1005, m, 40.0);
    
    assert(heap.currentSize == 5);
    assert(heap.nodes[0].videoId == 1002); // 50.0 should be root
    
    // Check all heapIndex mappings
    for (int i = 0; i < heap.currentSize; ++i) {
        int vid = heap.nodes[i].videoId;
        HashNode* hn = ht.search(vid);
        assert(hn != nullptr);
        assert(hn->heapIndex == i);
    }
    
    // Update 1001 to 60.0, should become root
    heap.updateOrInsert(ht, 1001, m, 60.0);
    assert(heap.nodes[0].videoId == 1001);
    assert(ht.search(1001)->heapIndex == 0);
    
    // Fill the heap beyond 100
    for (int i = 1; i <= 120; ++i) {
        heap.updateOrInsert(ht, 2000 + i, m, 1.0 * i);
    }
    
    assert(heap.currentSize == 100);
    
    // Verify all heapIndex bindings
    for (int i = 0; i < heap.currentSize; ++i) {
        int vid = heap.nodes[i].videoId;
        HashNode* hn = ht.search(vid);
        assert(hn != nullptr);
        assert(hn->heapIndex == i);
    }
    
    std::cout << "MaxHeap verification passed." << std::endl;
}

int main(int argc, char *argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--test") {
        testHashTable();
        testMaxHeap();
        return 0;
    }
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}

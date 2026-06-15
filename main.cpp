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
    // 12345 % 9973 = 2372
    // 12345 + 9973 = 22318
    // 22318 % 9973 = 2372
    VideoMetrics m2 = {200, 20, 10, 0.9};
    ht.insert(22318, m2, 90.0);
    assert(ht.collisionCount == 1);
    
    HashNode* node2 = ht.search(22318);
    assert(node2 != nullptr);
    assert(node2->heat == 90.0);
    
    std::cout << "HashTable verification passed." << std::endl;
}

int main(int argc, char *argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--test") {
        testHashTable();
        return 0;
    }
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}

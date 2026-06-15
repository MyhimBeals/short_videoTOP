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

#endif // VISUAL_WIDGETS_H

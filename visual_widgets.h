#ifndef VISUAL_WIDGETS_H
#define VISUAL_WIDGETS_H

#include <QWidget>
#include <QQueue>
#include <QTimer>
#include "data_structures.h"

struct AnimationTask {
    HeapNode initialNodes[100];
    int initialSize = 0;
    HeapStep steps[64];
    int stepCount = 0;
};

class HeapVisualWidget : public QWidget {
    Q_OBJECT
public:
    explicit HeapVisualWidget(QWidget *parent = nullptr);
    void updateData(const HeapNode* oldNodes, int oldSize,
                    const HeapNode* newNodes, int newSize, int newMinLeafIdx,
                    const HeapStep* steps = nullptr, int stepCount = 0);
protected:
    void paintEvent(QPaintEvent *event) override;
private slots:
    void onAnimStep();
private:
    // 动画状态与队列
    QTimer* m_animTimer;
    QQueue<AnimationTask> m_taskQueue;
    AnimationTask m_currentTask;
    int m_currentStepIdx;
    double m_animProgress;

    int m_activeSwapIdxA;
    int m_activeSwapIdxB;
    int m_activeReplaceIdx;

    // 虚拟节点（渲染使用）
    HeapNode m_virtualNodes[100];
    int m_virtualSize;
    int m_virtualMinLeafIdx;

    // 真实最终状态
    HeapNode m_realNodes[100];
    int m_realSize;
    int m_realMinLeafIdx;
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

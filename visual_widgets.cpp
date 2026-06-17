#include "visual_widgets.h"
#include <QPainter>
#include <QPainterPath>
#include <cmath>


HeapVisualWidget::HeapVisualWidget(QWidget *parent)
    : QWidget(parent)
    , m_currentStepIdx(0)
    , m_animProgress(0.0)
    , m_activeSwapIdxA(-1)
    , m_activeSwapIdxB(-1)
    , m_activeReplaceIdx(-1)
    , m_virtualSize(0)
    , m_virtualMinLeafIdx(-1)
    , m_realSize(0)
    , m_realMinLeafIdx(-1)
{
    setMinimumSize(600, 400);
    m_animTimer = new QTimer(this);
    connect(m_animTimer, &QTimer::timeout, this, &HeapVisualWidget::onAnimStep);

    // 初始化数组以防止未定义数据/垃圾内存被绘制
    for (int i = 0; i < 100; ++i) {
        m_virtualNodes[i] = HeapNode();
        m_realNodes[i] = HeapNode();
    }
}

void HeapVisualWidget::updateData(const HeapNode* oldNodes, int oldSize,
                                  const HeapNode* newNodes, int newSize, int newMinLeafIdx,
                                  const HeapStep* steps, int stepCount)
{
    m_realSize = newSize;
    m_realMinLeafIdx = newMinLeafIdx;
    for (int i = 0; i < newSize && i < 100; ++i) {
        m_realNodes[i] = newNodes[i];
    }
    for (int i = newSize; i < 100; ++i) {
        m_realNodes[i] = HeapNode();
    }

    if (steps != nullptr && stepCount > 0) {
        AnimationTask task;
        task.initialSize = oldSize;
        for (int i = 0; i < oldSize && i < 100; ++i) {
            task.initialNodes[i] = oldNodes[i];
        }
        for (int i = oldSize; i < 100; ++i) {
            task.initialNodes[i] = HeapNode();
        }
        task.stepCount = stepCount;
        for (int i = 0; i < stepCount && i < 64; ++i) {
            task.steps[i] = steps[i];
        }
        m_taskQueue.enqueue(task);

        if (!m_animTimer->isActive()) {
            m_currentStepIdx = 999; // 强制在下一帧出队
            m_animTimer->start(25); // 约40fps刷新
        }
    } else {
        m_taskQueue.clear();
        m_animTimer->stop();
        m_virtualSize = newSize;
        m_virtualMinLeafIdx = newMinLeafIdx;
        for (int i = 0; i < newSize && i < 100; ++i) {
            m_virtualNodes[i] = newNodes[i];
        }
        for (int i = newSize; i < 100; ++i) {
            m_virtualNodes[i] = HeapNode();
        }
        m_activeSwapIdxA = -1;
        m_activeSwapIdxB = -1;
        m_activeReplaceIdx = -1;
        update();
    }
}

void HeapVisualWidget::onAnimStep() {
    if (m_currentStepIdx >= m_currentTask.stepCount && m_taskQueue.isEmpty()) {
        m_animTimer->stop();
        m_virtualSize = m_realSize;
        m_virtualMinLeafIdx = m_realMinLeafIdx;
        for (int i = 0; i < m_realSize && i < 100; ++i) {
            m_virtualNodes[i] = m_realNodes[i];
        }
        for (int i = m_realSize; i < 100; ++i) {
            m_virtualNodes[i] = HeapNode();
        }
        m_activeSwapIdxA = -1;
        m_activeSwapIdxB = -1;
        m_activeReplaceIdx = -1;
        update();
        return;
    }

    if (m_currentStepIdx >= m_currentTask.stepCount) {
        m_currentTask = m_taskQueue.dequeue();
        m_currentStepIdx = 0;
        m_animProgress = 0.0;
        m_virtualSize = m_currentTask.initialSize;
        for (int i = 0; i < m_virtualSize && i < 100; ++i) {
            m_virtualNodes[i] = m_currentTask.initialNodes[i];
        }
        for (int i = m_virtualSize; i < 100; ++i) {
            m_virtualNodes[i] = HeapNode();
        }
    }

    const HeapStep& step = m_currentTask.steps[m_currentStepIdx];
    m_animProgress += 0.08;

    if (step.type == HeapStep::REPLACE) {
        m_activeReplaceIdx = step.idxA;
        m_activeSwapIdxA = -1;
        m_activeSwapIdxB = -1;
    } else if (step.type == HeapStep::SWAP) {
        m_activeSwapIdxA = step.idxA;
        m_activeSwapIdxB = step.idxB;
        m_activeReplaceIdx = -1;
    } else {
        m_activeReplaceIdx = -1;
        m_activeSwapIdxA = -1;
        m_activeSwapIdxB = -1;
    }

    if (m_animProgress >= 1.0) {
        if (step.type == HeapStep::REPLACE) {
            if (step.idxA >= 0 && step.idxA < m_virtualSize) {
                m_virtualNodes[step.idxA].videoId = step.videoIdA;
                m_virtualNodes[step.idxA].heat = step.heatA;
            }
        } else if (step.type == HeapStep::SWAP) {
            if (step.idxA >= 0 && step.idxA < m_virtualSize && step.idxB >= 0 && step.idxB < m_virtualSize) {
                HeapNode tmp = m_virtualNodes[step.idxA];
                m_virtualNodes[step.idxA] = m_virtualNodes[step.idxB];
                m_virtualNodes[step.idxB] = tmp;
            }
        }
        m_animProgress = 0.0;
        m_currentStepIdx++;
    }

    update();
}

void HeapVisualWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.fillRect(rect(), QColor("#ffffff"));

    if (m_virtualSize == 0) {
        painter.setPen(QColor("#64748b"));
        painter.setFont(QFont("Segoe UI", 14));
        painter.drawText(rect(), Qt::AlignCenter, "暂无排行数据");
        return;
    }

    int maxNodesToDraw = qMin(m_virtualSize, 31);
    QPointF nodeCoords[31];

    int levels = 5;
    double levelHeight = (height() - 80) / (levels - 0.5);
    double startY = 40;

    for (int i = 0; i < maxNodesToDraw; ++i) {
        int level = static_cast<int>(std::floor(std::log2(i + 1)));
        int nodesInLevel = 1 << level;
        int idxInLevel = i - (nodesInLevel - 1);

        double levelWidth = width();
        double spacingX = levelWidth / (nodesInLevel + 1);
        double x = spacingX * (idxInLevel + 1);
        double y = startY + level * levelHeight;

        nodeCoords[i] = QPointF(x, y);
    }

    if (m_activeSwapIdxA >= 0 && m_activeSwapIdxA < maxNodesToDraw &&
        m_activeSwapIdxB >= 0 && m_activeSwapIdxB < maxNodesToDraw)
    {
        QPointF posA = nodeCoords[m_activeSwapIdxA];
        QPointF posB = nodeCoords[m_activeSwapIdxB];
        double ratio = m_animProgress;
        nodeCoords[m_activeSwapIdxA] = posA * (1.0 - ratio) + posB * ratio;
        nodeCoords[m_activeSwapIdxB] = posB * (1.0 - ratio) + posA * ratio;
    }

    painter.setPen(QPen(QColor("#cbd5e1"), 2));
    for (int i = 0; i < maxNodesToDraw; ++i) {
        int leftChild = 2 * i + 1;
        int rightChild = 2 * i + 2;

        if (leftChild < maxNodesToDraw) {
            painter.drawLine(nodeCoords[i], nodeCoords[leftChild]);
        }
        if (rightChild < maxNodesToDraw) {
            painter.drawLine(nodeCoords[i], nodeCoords[rightChild]);
        }
    }

    double radius = 22;
    for (int i = 0; i < maxNodesToDraw; ++i) {
        QPointF center = nodeCoords[i];

        QColor bgColor("#2563eb");
        QColor strokeColor("#60a5fa");
        int strokeWidth = 2;

        if (i == 0) {
            bgColor = QColor("#d97706");
            strokeColor = QColor("#fbbf24");
            strokeWidth = 3;
        } else if (i == m_virtualMinLeafIdx) {
            bgColor = QColor("#dc2626");
            strokeColor = QColor("#fca5a5");
            strokeWidth = 3;
        }

        if (i == m_activeReplaceIdx) {
            int alpha = static_cast<int>(128 + 127 * std::sin(m_animProgress * 3.14159265 * 2.0));
            bgColor = QColor(220, 38, 38, alpha);
            strokeColor = QColor("#fbbf24");
            strokeWidth = 3;
        }

        painter.setBrush(bgColor);
        painter.setPen(QPen(strokeColor, strokeWidth));
        painter.drawEllipse(center, radius, radius);

        painter.setPen(Qt::white);
        painter.setFont(QFont("Segoe UI", 8, QFont::Bold));
        
        QString idStr = QString::number(m_virtualNodes[i].videoId);
        QString heatStr = QString::number(m_virtualNodes[i].heat, 'f', 1);

        painter.drawText(QRectF(center.x() - radius, center.y() - radius + 4, radius * 2, radius),
                         Qt::AlignCenter, idStr);
        painter.setFont(QFont("Segoe UI", 7, QFont::Normal));
        painter.drawText(QRectF(center.x() - radius, center.y() + 2, radius * 2, radius),
                         Qt::AlignCenter, heatStr);
    }

    // 3. 绘制图例
    painter.setPen(QColor("#1e293b"));
    painter.setFont(QFont("Segoe UI", 9));
    painter.drawText(15, height() - 20, "图例：");

    // 堆顶图例
    painter.setBrush(QColor("#d97706"));
    painter.setPen(QPen(QColor("#fbbf24"), 1));
    painter.drawEllipse(65, height() - 26, 8, 8);
    painter.setPen(QColor("#1e293b"));
    painter.drawText(80, height() - 20, "堆顶(最大值)");

    // 最小值图例
    painter.setBrush(QColor("#dc2626"));
    painter.setPen(QPen(QColor("#fca5a5"), 1));
    painter.drawEllipse(180, height() - 26, 8, 8);
    painter.setPen(QColor("#1e293b"));
    painter.drawText(195, height() - 20, "叶子节点最小值");

    // 其他节点图例
    painter.setBrush(QColor("#2563eb"));
    painter.setPen(QPen(QColor("#60a5fa"), 1));
    painter.drawEllipse(315, height() - 26, 8, 8);
    painter.setPen(QColor("#1e293b"));
    painter.drawText(330, height() - 20, "其他前100节点");
}

HashVisualWidget::HashVisualWidget(QWidget *parent)
    : QWidget(parent), m_hashTable(nullptr) {
    setMinimumSize(600, 400);
}

void HashVisualWidget::updateData(HashTable* hashTable) {
    m_hashTable = hashTable;
    update();
}

void HashVisualWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 绘制浅色背景
    painter.fillRect(rect(), QColor("#ffffff"));

    if (!m_hashTable || m_hashTable->totalCount == 0) {
        painter.setPen(QColor("#64748b"));
        painter.setFont(QFont("Segoe UI", 14));
        painter.drawText(rect(), Qt::AlignCenter, "暂无全量视频哈希数据");
        return;
    }

    // 1. 绘制顶部哈希表统计数据
    painter.setPen(QColor("#1e293b"));
    painter.setFont(QFont("Segoe UI", 10, QFont::Bold));
    painter.drawText(20, 30, "哈希表结构统计 (链地址法)：");
    
    painter.setFont(QFont("Segoe UI", 9));
    double collisionRate = (m_hashTable->totalCount > 0) 
        ? (static_cast<double>(m_hashTable->collisionCount) / m_hashTable->totalCount * 100.0) 
        : 0.0;
    
    QString statsStr = QString("全量视频数: %1 | 桶大小: %2 | 冲突发生次数: %3 | 冲突率: %4%")
                       .arg(m_hashTable->totalCount)
                       .arg(HashTable::BUCKET_SIZE)
                       .arg(m_hashTable->collisionCount)
                       .arg(collisionRate, 0, 'f', 2);
    painter.drawText(20, 50, statsStr);

    // 2. 绘制前 10 个有冲突/非空桶的链表图形
    int drawCount = 0;
    int maxBucketsToDraw = 10;
    double startY = 85;
    double bucketHeight = 30;
    double spacingY = 12;

    painter.setFont(QFont("Segoe UI", 8));

    for (int i = 0; i < HashTable::BUCKET_SIZE && drawCount < maxBucketsToDraw; ++i) {
        HashNode* head = m_hashTable->buckets[i];
        if (head == nullptr) continue; // 跳过空桶

        double y = startY + drawCount * (bucketHeight + spacingY);

        // A. 绘制桶索引框
        QRectF bucketRect(20, y, 90, bucketHeight);
        painter.setBrush(QColor("#f1f5f9"));
        painter.setPen(QPen(QColor("#cbd5e1"), 1));
        painter.drawRoundedRect(bucketRect, 4, 4);
        
        painter.setPen(QColor("#334155"));
        painter.drawText(bucketRect, Qt::AlignCenter, QString("桶 [%1]").arg(i));

        // B. 依次绘制链表节点
        double currentX = 130;
        HashNode* curr = head;
        int nodesInChain = 0;

        while (curr != nullptr && nodesInChain < 5) {
            // 绘制箭头线
            painter.setPen(QPen(QColor("#94a3b8"), 1.5));
            painter.drawLine(currentX - 20, y + bucketHeight / 2, currentX, y + bucketHeight / 2);
            // 绘制箭头尖角
            painter.drawLine(currentX - 5, y + bucketHeight / 2 - 4, currentX, y + bucketHeight / 2);
            painter.drawLine(currentX - 5, y + bucketHeight / 2 + 4, currentX, y + bucketHeight / 2);

            // 绘制链节点矩形
            QRectF nodeRect(currentX, y, 120, bucketHeight);
            
            // 如果节点也在堆中（heapIndex != -1），使用绿色边框高亮
            if (curr->heapIndex != -1) {
                painter.setBrush(QColor("#d1fae5"));
                painter.setPen(QPen(QColor("#10b981"), 2));
            } else {
                painter.setBrush(QColor("#f8fafc"));
                painter.setPen(QPen(QColor("#cbd5e1"), 1));
            }
            painter.drawRoundedRect(nodeRect, 4, 4);

            // 绘制文字内容
            if (curr->heapIndex != -1) {
                painter.setPen(QColor("#065f46"));
            } else {
                painter.setPen(QColor("#334155"));
            }
            QString nodeText = QString("ID:%1 H:%2")
                               .arg(curr->videoId)
                               .arg(curr->heat, 0, 'f', 1);
            if (curr->heapIndex != -1) {
                nodeText += QString(" [堆:%1]").arg(curr->heapIndex);
            }
            painter.drawText(nodeRect, Qt::AlignCenter, nodeText);

            currentX += 145;
            curr = curr->next;
            nodesInChain++;
        }

        // 如果链条非常长，绘制一个“...”表示省略
        if (curr != nullptr) {
            painter.setPen(QPen(QColor("#94a3b8"), 1.5));
            painter.drawLine(currentX - 20, y + bucketHeight / 2, currentX - 5, y + bucketHeight / 2);
            painter.setPen(QColor("#64748b"));
            painter.drawText(QRectF(currentX - 5, y, 30, bucketHeight), Qt::AlignCenter, "...");
        }

        drawCount++;
    }
}

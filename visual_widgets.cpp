#include "visual_widgets.h"
#include <QPainter>
#include <QPainterPath>
#include <cmath>

HeapVisualWidget::HeapVisualWidget(QWidget *parent)
    : QWidget(parent), m_size(0), m_minLeafIdx(-1) {
    setMinimumSize(600, 400);
}

void HeapVisualWidget::updateData(const HeapNode* nodes, int size, int minLeafIdx) {
    m_size = size;
    m_minLeafIdx = minLeafIdx;
    for (int i = 0; i < size && i < 100; ++i) {
        m_nodes[i] = nodes[i];
    }
    update();
}

void HeapVisualWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 绘制暗黑背景
    painter.fillRect(rect(), QColor("#1e1e24"));

    if (m_size == 0) {
        painter.setPen(QColor("#a1a1aa"));
        painter.setFont(QFont("Segoe UI", 14));
        painter.drawText(rect(), Qt::AlignCenter, "暂无排行数据");
        return;
    }

    // 只绘制前31个节点（共5层），防止界面过于拥挤
    int maxNodesToDraw = qMin(m_size, 31);
    QPointF nodeCoords[31];

    int levels = 5;
    double levelHeight = (height() - 80) / (levels - 0.5);
    double startY = 40;

    // 计算各层节点坐标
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

    // 1. 先绘制连线
    painter.setPen(QPen(QColor("#4b5563"), 2));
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

    // 2. 绘制节点圆形和数据
    double radius = 22;
    for (int i = 0; i < maxNodesToDraw; ++i) {
        QPointF center = nodeCoords[i];

        // 默认背景色为蓝灰色
        QColor bgColor("#2563eb");
        QColor strokeColor("#60a5fa");
        int strokeWidth = 2;

        if (i == 0) {
            // 堆顶（最大值）使用金黄色
            bgColor = QColor("#d97706");
            strokeColor = QColor("#fbbf24");
            strokeWidth = 3;
        } else if (i == m_minLeafIdx) {
            // 叶子节点最小值使用淡红色
            bgColor = QColor("#dc2626");
            strokeColor = QColor("#fca5a5");
            strokeWidth = 3;
        }

        // 绘制圆形背景
        painter.setBrush(bgColor);
        painter.setPen(QPen(strokeColor, strokeWidth));
        painter.drawEllipse(center, radius, radius);

        // 绘制文字
        painter.setPen(Qt::white);
        painter.setFont(QFont("Segoe UI", 8, QFont::Bold));
        
        QString idStr = QString::number(m_nodes[i].videoId);
        QString heatStr = QString::number(m_nodes[i].heat, 'f', 1);

        // 居中打印ID和热度值
        painter.drawText(QRectF(center.x() - radius, center.y() - radius + 4, radius * 2, radius),
                         Qt::AlignCenter, idStr);
        painter.setFont(QFont("Segoe UI", 7, QFont::Normal));
        painter.drawText(QRectF(center.x() - radius, center.y() + 2, radius * 2, radius),
                         Qt::AlignCenter, heatStr);
    }

    // 3. 绘制图例
    painter.setPen(Qt::white);
    painter.setFont(QFont("Segoe UI", 9));
    painter.drawText(15, height() - 20, "图例：");

    // 堆顶图例
    painter.setBrush(QColor("#d97706"));
    painter.setPen(QPen(QColor("#fbbf24"), 1));
    painter.drawEllipse(65, height() - 26, 8, 8);
    painter.setPen(Qt::white);
    painter.drawText(80, height() - 20, "堆顶(最大值)");

    // 最小值图例
    painter.setBrush(QColor("#dc2626"));
    painter.setPen(QPen(QColor("#fca5a5"), 1));
    painter.drawEllipse(180, height() - 26, 8, 8);
    painter.setPen(Qt::white);
    painter.drawText(195, height() - 20, "叶子节点最小值");

    // 其他节点图例
    painter.setBrush(QColor("#2563eb"));
    painter.setPen(QPen(QColor("#60a5fa"), 1));
    painter.drawEllipse(315, height() - 26, 8, 8);
    painter.setPen(Qt::white);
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

    // 绘制暗黑背景
    painter.fillRect(rect(), QColor("#1e1e24"));

    if (!m_hashTable || m_hashTable->totalCount == 0) {
        painter.setPen(QColor("#a1a1aa"));
        painter.setFont(QFont("Segoe UI", 14));
        painter.drawText(rect(), Qt::AlignCenter, "暂无全量视频哈希数据");
        return;
    }

    // 1. 绘制顶部哈希表统计数据
    painter.setPen(Qt::white);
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
        painter.setBrush(QColor("#374151"));
        painter.setPen(QPen(QColor("#9ca3af"), 1));
        painter.drawRoundedRect(bucketRect, 4, 4);
        
        painter.setPen(Qt::white);
        painter.drawText(bucketRect, Qt::AlignCenter, QString("桶 [%1]").arg(i));

        // B. 依次绘制链表节点
        double currentX = 130;
        HashNode* curr = head;
        int nodesInChain = 0;

        while (curr != nullptr && nodesInChain < 5) {
            // 绘制箭头线
            painter.setPen(QPen(QColor("#a1a1aa"), 1.5));
            painter.drawLine(currentX - 20, y + bucketHeight / 2, currentX, y + bucketHeight / 2);
            // 绘制箭头尖角
            painter.drawLine(currentX - 5, y + bucketHeight / 2 - 4, currentX, y + bucketHeight / 2);
            painter.drawLine(currentX - 5, y + bucketHeight / 2 + 4, currentX, y + bucketHeight / 2);

            // 绘制链节点矩形
            QRectF nodeRect(currentX, y, 120, bucketHeight);
            
            // 如果节点也在堆中（heapIndex != -1），使用绿色边框高亮
            if (curr->heapIndex != -1) {
                painter.setBrush(QColor("#065f46"));
                painter.setPen(QPen(QColor("#34d399"), 2));
            } else {
                painter.setBrush(QColor("#1f2937"));
                painter.setPen(QPen(QColor("#4b5563"), 1));
            }
            painter.drawRoundedRect(nodeRect, 4, 4);

            // 绘制文字内容
            painter.setPen(Qt::white);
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
            painter.setPen(QPen(QColor("#a1a1aa"), 1.5));
            painter.drawLine(currentX - 20, y + bucketHeight / 2, currentX - 5, y + bucketHeight / 2);
            painter.setPen(Qt::white);
            painter.drawText(QRectF(currentX - 5, y, 30, bucketHeight), Qt::AlignCenter, "...");
        }

        drawCount++;
    }
}

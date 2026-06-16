#include "mainwindow.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QTime>
#include <cstdlib>
#include <ctime>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_wPlay(0.4)
    , m_wLike(0.3)
    , m_wShare(0.2)
    , m_wFinish(0.1)
    , m_simVideoIdCounter(1000)
{
    // 初始化随机数种子
    std::srand(std::time(nullptr));

    setWindowTitle("短视频热度排行榜系统 — 数据结构课程设计");
    resize(1300, 800);

    setupUI();

    // 绑定底层日志回调
    m_hashTable.setLogCallback([this](const std::string& msg){
        this->appendLog("HASH", QString::fromStdString(msg));
    });
    m_maxHeap.setLogCallback([this](const std::string& msg){
        this->appendLog("HEAP", QString::fromStdString(msg));
    });

    // 创建模拟器定时器
    m_simTimer = new QTimer(this);
    connect(m_simTimer, &QTimer::timeout, this, &MainWindow::onSimTimerTimeout);

    // 预先生成150个视频的模拟数据，使系统初始即填满最大堆（大小100）并存在哈希表中
    generateSimulatedData(150);

    // 刷新显示
    updateUI(true);
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI() {
    // 设置经典极简白与现代蓝主题样式表（QSS）
    this->setStyleSheet(R"(
        QMainWindow { background-color: #f8fafc; }
        QWidget { color: #1e293b; font-family: 'Segoe UI', 'Microsoft YaHei', Arial; font-size: 13px; }
        QGroupBox { border: 1px solid #cbd5e1; border-radius: 6px; margin-top: 12px; padding: 10px; font-weight: bold; }
        QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 3px 0 3px; color: #64748b; }
        QTableWidget { background-color: #ffffff; gridline-color: #e2e8f0; border: 1px solid #cbd5e1; border-radius: 4px; }
        QTableWidget::item { padding: 4px; }
        QTableWidget::item:selected { background-color: #3b82f6; color: white; }
        QHeaderView::section { background-color: #f1f5f9; color: #475569; padding: 6px; border: 1px solid #cbd5e1; font-weight: bold; }
        QPushButton { background-color: #2563eb; border: none; border-radius: 4px; padding: 6px 12px; font-weight: bold; color: white; }
        QPushButton:hover { background-color: #1d4ed8; }
        QPushButton:pressed { background-color: #1e40af; }
        QLineEdit { background-color: #ffffff; border: 1px solid #cbd5e1; border-radius: 4px; padding: 4px; color: #1e293b; }
        QLineEdit:focus { border: 1px solid #3b82f6; }
        QSlider::groove:horizontal { border: 1px solid #cbd5e1; height: 6px; background: #e2e8f0; border-radius: 3px; }
        QSlider::handle:horizontal { background: #3b82f6; border: 1px solid #1d4ed8; width: 14px; height: 14px; margin: -4px 0; border-radius: 7px; }
        QSlider::handle:horizontal:hover { background: #60a5fa; }
        QTabWidget::pane { border: 1px solid #cbd5e1; background: #ffffff; border-radius: 4px; }
        QTabBar::tab { background: #f1f5f9; padding: 8px 16px; border: 1px solid #cbd5e1; border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; color: #64748b; }
        QTabBar::tab:selected { background: #ffffff; color: #1e293b; font-weight: bold; }
        QPlainTextEdit { background-color: #f8fafc; border: 1px solid #cbd5e1; border-radius: 4px; padding: 4px; font-family: Consolas, 'Courier New', monospace; color: #334155; }
    )");

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QHBoxLayout* mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ================== 左半部分：控制区与排行榜列表 ==================
    QVBoxLayout* leftLayout = new QVBoxLayout();
    leftLayout->setSpacing(8);

    // 1. 权重公式系数面板
    QGroupBox* weightGroup = new QGroupBox("热度计算系数设置 (四者之和必须为 1.0)", this);
    QFormLayout* weightForm = new QFormLayout(weightGroup);
    weightForm->setVerticalSpacing(6);
    weightForm->setLabelAlignment(Qt::AlignRight);

    m_sliderPlay = new QSlider(Qt::Horizontal, this);
    m_sliderPlay->setRange(0, 100);
    m_sliderPlay->setValue(40);
    m_labelPlay = new QLabel("40%", this);
    weightForm->addRow("播放量权重:", m_sliderPlay);
    weightForm->addRow("", m_labelPlay);

    m_sliderLike = new QSlider(Qt::Horizontal, this);
    m_sliderLike->setRange(0, 100);
    m_sliderLike->setValue(30);
    m_labelLike = new QLabel("30%", this);
    weightForm->addRow("点赞数权重:", m_sliderLike);
    weightForm->addRow("", m_labelLike);

    m_sliderShare = new QSlider(Qt::Horizontal, this);
    m_sliderShare->setRange(0, 100);
    m_sliderShare->setValue(20);
    m_labelShare = new QLabel("20%", this);
    weightForm->addRow("分享数权重:", m_sliderShare);
    weightForm->addRow("", m_labelShare);

    m_sliderFinish = new QSlider(Qt::Horizontal, this);
    m_sliderFinish->setRange(0, 100);
    m_sliderFinish->setValue(10);
    m_labelFinish = new QLabel("10%", this);
    weightForm->addRow("完播率权重:", m_sliderFinish);
    weightForm->addRow("", m_labelFinish);

    connect(m_sliderPlay, &QSlider::valueChanged, this, &MainWindow::onWeightChanged);
    connect(m_sliderLike, &QSlider::valueChanged, this, &MainWindow::onWeightChanged);
    connect(m_sliderShare, &QSlider::valueChanged, this, &MainWindow::onWeightChanged);
    connect(m_sliderFinish, &QSlider::valueChanged, this, &MainWindow::onWeightChanged);

    leftLayout->addWidget(weightGroup);

    // 2. 模拟器与手动插入区
    QHBoxLayout* actionLayout = new QHBoxLayout();
    
    QGroupBox* simGroup = new QGroupBox("互动模拟器", this);
    QVBoxLayout* simLayout = new QVBoxLayout(simGroup);
    m_btnToggleSim = new QPushButton("一键启动模拟数据流", this);
    m_btnToggleSim->setStyleSheet("background-color: #10b981;");
    simLayout->addWidget(m_btnToggleSim);
    connect(m_btnToggleSim, &QPushButton::clicked, this, &MainWindow::onSimToggleClicked);
    actionLayout->addWidget(simGroup);

    QGroupBox* manualGroup = new QGroupBox("手动录入/更新视频数据", this);
    QFormLayout* manualForm = new QFormLayout(manualGroup);
    manualForm->setVerticalSpacing(4);

    m_inputVideoId = new QLineEdit(this);
    m_inputVideoId->setPlaceholderText("6位整数，如 100001");
    m_inputPlay = new QLineEdit("0", this);
    m_inputLike = new QLineEdit("0", this);
    m_inputShare = new QLineEdit("0", this);
    m_inputFinish = new QLineEdit("0.0", this);

    manualForm->addRow("视频 ID:", m_inputVideoId);
    manualForm->addRow("播放/点赞/分享:", m_inputPlay);
    
    // 合并一行展示
    QHBoxLayout* valLayout = new QHBoxLayout();
    valLayout->addWidget(m_inputPlay);
    valLayout->addWidget(m_inputLike);
    valLayout->addWidget(m_inputShare);
    manualForm->addRow("播放/点赞/分享:", valLayout);
    manualForm->addRow("完播率 (0-1.0):", m_inputFinish);

    m_btnManualUpdate = new QPushButton("录入并计算热度", this);
    manualForm->addRow("", m_btnManualUpdate);
    connect(m_btnManualUpdate, &QPushButton::clicked, this, &MainWindow::onManualUpdateClicked);
    
    actionLayout->addWidget(manualGroup);
    leftLayout->addLayout(actionLayout);

    // 3. TOP100排行榜视图
    QGroupBox* listGroup = new QGroupBox("实时热度排行榜 TOP100", this);
    QVBoxLayout* listLayout = new QVBoxLayout(listGroup);
    m_rankList = new QTableWidget(100, 7, this);
    m_rankList->setHorizontalHeaderLabels({"排名", "视频 ID", "热度值", "播放量", "点赞数", "分享数", "完播率"});
    m_rankList->verticalHeader()->setVisible(false);
    m_rankList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_rankList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_rankList->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    listLayout->addWidget(m_rankList);
    
    leftLayout->addWidget(listGroup);

    // 4. 底层算法运行日志控制台
    QGroupBox* consoleGroup = new QGroupBox("系统数据结构底层运行日志 (实时)", this);
    QVBoxLayout* consoleLayout = new QVBoxLayout(consoleGroup);
    m_logConsole = new QPlainTextEdit(this);
    m_logConsole->setReadOnly(true);
    m_logConsole->setMaximumHeight(130);
    consoleLayout->addWidget(m_logConsole);
    leftLayout->addWidget(consoleGroup);

    mainLayout->addLayout(leftLayout, 5); // 占5分宽度

    // ================== 右半部分：数据结构可视化区 ==================
    m_tabWidget = new QTabWidget(this);
    m_heapVisualWidget = new HeapVisualWidget(this);
    m_hashVisualWidget = new HashVisualWidget(this);

    m_tabWidget->addTab(m_heapVisualWidget, "最大堆二叉完全树展示 (前31个节点)");
    m_tabWidget->addTab(m_hashVisualWidget, "哈希表拉链冲突链表展示 (非空桶)");

    mainLayout->addWidget(m_tabWidget, 6); // 占6分宽度
}

void MainWindow::onWeightChanged() {
    double wPlay = m_sliderPlay->value();
    double wLike = m_sliderLike->value();
    double wShare = m_sliderShare->value();
    double wFinish = m_sliderFinish->value();

    double sum = wPlay + wLike + wShare + wFinish;
    if (sum < 1.0) {
        sum = 1.0;
    }

    // 归一化权重分配
    m_wPlay = wPlay / sum;
    m_wLike = wLike / sum;
    m_wShare = wShare / sum;
    m_wFinish = wFinish / sum;

    m_labelPlay->setText(QString::number(m_wPlay * 100.0, 'f', 1) + "%");
    m_labelLike->setText(QString::number(m_wLike * 100.0, 'f', 1) + "%");
    m_labelShare->setText(QString::number(m_wShare * 100.0, 'f', 1) + "%");
    m_labelFinish->setText(QString::number(m_wFinish * 100.0, 'f', 1) + "%");

    // 权重改变，全量重新计算热度并重构堆
    m_logConsole->clear();
    appendLog("SYSTEM", "热度公式权重被修改，全量视频重新计算热度并重构堆。");
    recalculateAllHeats();
    updateUI(true);
}

void MainWindow::recalculateAllHeats() {
    // 重构堆前先清空堆
    m_maxHeap.clear();

    // 遍历哈希表，重置每一个视频的 heapIndex 为 -1，并重算热度值
    for (int i = 0; i < HashTable::BUCKET_SIZE; ++i) {
        HashNode* curr = m_hashTable.buckets[i];
        while (curr != nullptr) {
            curr->heapIndex = -1; // 先暂时移出堆
            
            // 热度公式：热度 = wPlay*播放量 + wLike*点赞 + wShare*分享 + wFinish*完播率*100
            curr->heat = m_wPlay * curr->metrics.playCount +
                         m_wLike * curr->metrics.likeCount +
                         m_wShare * curr->metrics.shareCount +
                         m_wFinish * curr->metrics.completionRate * 100.0;
            
            curr = curr->next;
        }
    }

    // 重新遍历哈希表，将所有视频尝试插入最大堆，最终筛选出TOP100
    for (int i = 0; i < HashTable::BUCKET_SIZE; ++i) {
        HashNode* curr = m_hashTable.buckets[i];
        while (curr != nullptr) {
            // 直接往堆中更新/插入，内部会自动实现TOP100的自适应替换
            m_maxHeap.updateOrInsert(m_hashTable, curr->videoId, curr->metrics, curr->heat);
            curr = curr->next;
        }
    }
}

void MainWindow::onManualUpdateClicked() {
    bool ok;
    int vid = m_inputVideoId->text().toInt(&ok);
    if (!ok || vid <= 0) {
        QMessageBox::warning(this, "输入错误", "请输入合法的正整数视频ID！");
        return;
    }

    int plays = m_inputPlay->text().toInt(&ok);
    int likes = m_inputLike->text().toInt(&ok);
    int shares = m_inputShare->text().toInt(&ok);
    double finish = m_inputFinish->text().toDouble(&ok);

    if (plays < 0 || likes < 0 || shares < 0 || finish < 0.0 || finish > 1.0) {
        QMessageBox::warning(this, "输入错误", "指标数值不合法，请检查（完播率必须在 0.0-1.0 之间）！");
        return;
    }

    // 计算热度
    double heat = m_wPlay * plays + m_wLike * likes + m_wShare * shares + m_wFinish * finish * 100.0;

    // 备份堆以供动画回放
    HeapNode oldNodes[100];
    int oldSize = m_maxHeap.currentSize;
    for (int i = 0; i < oldSize; ++i) oldNodes[i] = m_maxHeap.nodes[i];

    // 更新到底层数据结构中
    m_maxHeap.updateOrInsert(m_hashTable, vid, {plays, likes, shares, finish}, heat);

    m_heapVisualWidget->updateData(oldNodes, oldSize, m_maxHeap.nodes, m_maxHeap.currentSize, m_maxHeap.findMinLeafIndex(), m_maxHeap.steps, m_maxHeap.stepCount);

    updateUI(false);
}

void MainWindow::onSimToggleClicked() {
    if (m_simTimer->isActive()) {
        m_simTimer->stop();
        m_btnToggleSim->setText("一键启动模拟数据流");
        m_btnToggleSim->setStyleSheet("background-color: #10b981; color: white; font-weight: bold;");
    } else {
        m_simTimer->start(2000); // 每2000ms触发一次，约2秒进行一次算法动画展示
        m_btnToggleSim->setText("一键停止模拟数据流");
        m_btnToggleSim->setStyleSheet("background-color: #dc2626; color: white; font-weight: bold;");
    }
}

void MainWindow::onSimTimerTimeout() {
    // 每次触发，模拟产生 1 次视频互动事件，以契合 2s 的动画与日志
    // 75% 概率：随机更新堆中已有的视频热度（加剧榜单争夺）
    // 25% 概率：产生新视频，可能冲击 TOP100 榜单
    if (m_maxHeap.currentSize > 0 && (std::rand() % 100 < 75)) {
        // 避开根节点，确保更新后有向上 SWAP 交换动画
        int idx = (m_maxHeap.currentSize > 1) ? (1 + std::rand() % (m_maxHeap.currentSize - 1)) : 0;
        int vid = m_maxHeap.nodes[idx].videoId;
        
        HashNode* node = m_hashTable.search(vid);
        if (node) {
            // 增加极大幅度的指标数值以确保热度大幅跃升，从而 100% 触发向上交换 (SWAP) 动画
            node->metrics.playCount += 800 + std::rand() % 1500;
            node->metrics.likeCount += 200 + std::rand() % 500;
            node->metrics.shareCount += 100 + std::rand() % 300;
            node->metrics.completionRate = std::min(1.0, node->metrics.completionRate + 0.1);

            double heat = m_wPlay * node->metrics.playCount +
                         m_wLike * node->metrics.likeCount +
                         m_wShare * node->metrics.shareCount +
                         m_wFinish * node->metrics.completionRate * 100.0;
            
            // 备份旧状态
            HeapNode oldNodes[100];
            int oldSize = m_maxHeap.currentSize;
            for (int i = 0; i < oldSize; ++i) oldNodes[i] = m_maxHeap.nodes[i];

            m_maxHeap.updateOrInsert(m_hashTable, vid, node->metrics, heat);

            m_heapVisualWidget->updateData(oldNodes, oldSize, m_maxHeap.nodes, m_maxHeap.currentSize, m_maxHeap.findMinLeafIndex(), m_maxHeap.steps, m_maxHeap.stepCount);
        }
    } else {
        m_simVideoIdCounter++;
        int vid = 100000 + m_simVideoIdCounter;

        VideoMetrics m;
        m.playCount = 100 + std::rand() % 1000;
        m.likeCount = std::rand() % 300;
        m.shareCount = std::rand() % 150;
        m.completionRate = 0.1 + (std::rand() % 90) / 100.0;

        double heat = m_wPlay * m.playCount +
                     m_wLike * m.likeCount +
                     m_wShare * m.shareCount +
                     m_wFinish * m.completionRate * 100.0;

        // 获取最小叶子节点及其父节点的热度值，确保必定触发 REPLACE 并向上 SWAP 交换
        double targetHeat = 0.0;
        if (m_maxHeap.currentSize > 0) {
            int minLeafIdx = m_maxHeap.findMinLeafIndex();
            targetHeat = m_maxHeap.nodes[minLeafIdx].heat;
            if (minLeafIdx > 0) {
                int parentIdx = (minLeafIdx - 1) / 2;
                targetHeat = std::max(targetHeat, m_maxHeap.nodes[parentIdx].heat);
            }
        }

        // 如果新生成的热度不足，计算补偿以大于目标热度
        if (heat <= targetHeat) {
            double neededExtra = targetHeat - heat;
            if (m_wPlay > 0.01) {
                m.playCount += static_cast<int>(neededExtra / m_wPlay) + 100;
            } else if (m_wLike > 0.01) {
                m.likeCount += static_cast<int>(neededExtra / m_wLike) + 100;
            } else {
                m.shareCount += static_cast<int>(neededExtra / (m_wShare > 0.01 ? m_wShare : 1.0)) + 100;
            }
            
            // 重新计算热度值
            heat = m_wPlay * m.playCount +
                   m_wLike * m.likeCount +
                   m_wShare * m.shareCount +
                   m_wFinish * m.completionRate * 100.0;
        }

        // 备份旧状态
        HeapNode oldNodes[100];
        int oldSize = m_maxHeap.currentSize;
        for (int i = 0; i < oldSize; ++i) oldNodes[i] = m_maxHeap.nodes[i];

        m_maxHeap.updateOrInsert(m_hashTable, vid, m, heat);

        m_heapVisualWidget->updateData(oldNodes, oldSize, m_maxHeap.nodes, m_maxHeap.currentSize, m_maxHeap.findMinLeafIndex(), m_maxHeap.steps, m_maxHeap.stepCount);
    }

    updateUI(false);
}

void MainWindow::generateSimulatedData(int count) {
    // 批量添加 count 个初始测试视频
    for (int i = 0; i < count; ++i) {
        m_simVideoIdCounter++;
        int vid = 100000 + m_simVideoIdCounter;

        VideoMetrics m;
        m.playCount = std::rand() % 2000;
        m.likeCount = std::rand() % 600;
        m.shareCount = std::rand() % 300;
        m.completionRate = (std::rand() % 101) / 100.0;

        double heat = m_wPlay * m.playCount +
                     m_wLike * m.likeCount +
                     m_wShare * m.shareCount +
                     m_wFinish * m.completionRate * 100.0;

        m_maxHeap.updateOrInsert(m_hashTable, vid, m, heat);
    }
}

void MainWindow::updateUI(bool updateHeap) {
    // 1. 将前100大顶堆拷贝出来进行排序，以便在表格中按热度降序显示
    int size = m_maxHeap.currentSize;
    HeapNode sortedNodes[100];
    for (int i = 0; i < size; ++i) {
        sortedNodes[i] = m_maxHeap.nodes[i];
    }

    // 采用底层冒泡排序或选择排序（避免使用 std::sort 保证课程设计的纯度）
    for (int i = 0; i < size - 1; ++i) {
        int maxIdx = i;
        for (int j = i + 1; j < size; ++j) {
            if (sortedNodes[j].heat > sortedNodes[maxIdx].heat) {
                maxIdx = j;
            }
        }
        if (maxIdx != i) {
            HeapNode temp = sortedNodes[i];
            sortedNodes[i] = sortedNodes[maxIdx];
            sortedNodes[maxIdx] = temp;
        }
    }

    // 更新 QTableWidget
    m_rankList->clearContents();
    for (int i = 0; i < 100; ++i) {
        if (i < size) {
            m_rankList->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
            m_rankList->setItem(i, 1, new QTableWidgetItem(QString::number(sortedNodes[i].videoId)));
            m_rankList->setItem(i, 2, new QTableWidgetItem(QString::number(sortedNodes[i].heat, 'f', 1)));
            m_rankList->setItem(i, 3, new QTableWidgetItem(QString::number(sortedNodes[i].metrics.playCount)));
            m_rankList->setItem(i, 4, new QTableWidgetItem(QString::number(sortedNodes[i].metrics.likeCount)));
            m_rankList->setItem(i, 5, new QTableWidgetItem(QString::number(sortedNodes[i].metrics.shareCount)));
            m_rankList->setItem(i, 6, new QTableWidgetItem(QString::number(sortedNodes[i].metrics.completionRate * 100.0, 'f', 1) + "%"));
        } else {
            // 空余行填空
            for (int col = 0; col < 7; ++col) {
                m_rankList->setItem(i, col, new QTableWidgetItem(""));
            }
        }
    }

    // 2. 刷新最大堆可视化组件
    if (updateHeap) {
        m_heapVisualWidget->updateData(nullptr, 0, m_maxHeap.nodes, m_maxHeap.currentSize, m_maxHeap.findMinLeafIndex(), nullptr, 0);
    }

    // 3. 刷新哈希表可视化组件
    m_hashVisualWidget->updateData(&m_hashTable);
}

void MainWindow::appendLog(const QString& type, const QString& msg) {
    QString color = "#475569";
    if (type == "HASH") {
        color = "#b91c1c"; // 深红表哈希碰撞
    } else if (type == "HEAP") {
        if (msg.contains("交换")) {
            color = "#d97706"; // 深琥珀色表堆交换
        } else if (msg.contains("替换")) {
            color = "#1d4ed8"; // 深蓝表叶子节点替换
        } else {
            color = "#047857"; // 深绿表其他更新/插入
        }
    } else if (type == "SYSTEM") {
        color = "#7c3aed"; // 深紫表系统重置
    }
    
    QString timeStr = QTime::currentTime().toString("hh:mm:ss.zzz");
    QString htmlMsg = QString("[%1] <font color='%2'><b>[%3]</b> %4</font>")
                      .arg(timeStr)
                      .arg(color)
                      .arg(type)
                      .arg(msg.toHtmlEscaped());
    
    m_logConsole->appendHtml(htmlMsg);
}

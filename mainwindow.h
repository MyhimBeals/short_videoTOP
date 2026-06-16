#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QTimer>
#include <QTabWidget>
#include <QPlainTextEdit>
#include "data_structures.h"
#include "visual_widgets.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onWeightChanged();
    void onManualUpdateClicked();
    void onSimToggleClicked();
    void onSimTimerTimeout();

private:
    void setupUI();
    void updateUI(bool updateHeap = false);
    void recalculateAllHeats();
    void generateSimulatedData(int count);
    void appendLog(const QString& type, const QString& msg);

    // 数据结构
    HashTable m_hashTable;
    MaxHeap m_maxHeap;

    // 热度计算权重
    double m_wPlay;
    double m_wLike;
    double m_wShare;
    double m_wFinish;

    // 交互界面组件
    QTableWidget* m_rankList;
    
    QSlider* m_sliderPlay;
    QSlider* m_sliderLike;
    QSlider* m_sliderShare;
    QSlider* m_sliderFinish;

    QLabel* m_labelPlay;
    QLabel* m_labelLike;
    QLabel* m_labelShare;
    QLabel* m_labelFinish;

    QLineEdit* m_inputVideoId;
    QLineEdit* m_inputPlay;
    QLineEdit* m_inputLike;
    QLineEdit* m_inputShare;
    QLineEdit* m_inputFinish;
    QPushButton* m_btnManualUpdate;

    QPushButton* m_btnToggleSim;
    QTimer* m_simTimer;

    QTabWidget* m_tabWidget;
    HeapVisualWidget* m_heapVisualWidget;
    HashVisualWidget* m_hashVisualWidget;
    QPlainTextEdit* m_logConsole;

    // 保存模拟产生的数据生成计数，以便生成连续有意义的新增ID
    int m_simVideoIdCounter;
};

#endif // MAINWINDOW_H

# 界面白底化主题改造设计说明书

本说明书阐述了将“短视频热度排行榜系统”界面主题从暗黑风格改造为白色/浅色风格的详细设计方案。

## 1. 界面整体 QSS 样式改造

在 [mainwindow.cpp](file:///d:/short_videoTOP/mainwindow.cpp) 的 `MainWindow::setupUI()` 中，旧的样式表被设定为暗黑主题。我们将其全部改造为符合“经典极简白与现代蓝”的主题方案：

| 控件类型 / 区域 | 属性 | 新配色方案 | 设计考虑 |
| :--- | :--- | :--- | :--- |
| **QMainWindow** | `background-color` | `#f8fafc` | 现代淡灰白，减少纯白的刺眼感 |
| **QWidget** | `color` <br> `font-family` <br> `font-size` | `#1e293b` <br> `'Segoe UI', 'Microsoft YaHei', Arial` <br> `13px` | 深灰蓝色字符，清晰高对比度，字体保持现代无衬线 |
| **QGroupBox** | `border` <br> `border-radius` <br> `margin-top` / `padding` | `1px solid #cbd5e1` (Slate 200) <br> `6px` <br> `12px` / `10px` | 柔和的浅色边框 |
| **QGroupBox::title** | `color` | `#64748b` (Slate 500) | 标题文字设为灰色以淡化辅助信息 |
| **QTableWidget** | `background-color` <br> `gridline-color` <br> `border` | `#ffffff` (纯白) <br> `#e2e8f0` (Slate 100) <br> `1px solid #cbd5e1` | 保持表格纯净明亮，网格线极其浅，突出数据内容 |
| **QTableWidget::item:selected** | `background-color` <br> `color` | `#3b82f6` (现代蓝) <br> `#ffffff` | 选中项高亮，使用高饱和度的蓝色与白色文字 |
| **QHeaderView::section** | `background-color` <br> `color` <br> `border` | `#f1f5f9` (Slate 100) <br> `#475569` (Slate 600) <br> `1px solid #cbd5e1` | 表头与数据区域形成层级对比，文字加粗 |
| **QPushButton** *(普通)* | `background-color` <br> `hover` <br> `pressed` | `#2563eb` <br> `#1d4ed8` <br> `#1e40af` | 主动交互按钮采用深蓝色系，点击回显自然 |
| **QPushButton** *(模拟器)* | `background-color` | 启动状态: `#10b981` (绿色) <br> 停止状态: `#ef4444` (红色) | 动作状态色彩保持原样但微调为契合亮色底的色值 |
| **QLineEdit** | `background-color` <br> `border` <br> `color` <br> `focus` | `#ffffff` <br> `1px solid #cbd5e1` <br> `#1e293b` <br> `border: 1px solid #3b82f6` | 传统亮色输入框，聚焦时边框变蓝 |
| **QSlider 沟槽** | `background` <br> `border` | `#e2e8f0` <br> `1px solid #cbd5e1` | 滑轨由黑变亮 |
| **QSlider 滑块** | `background` <br> `hover` | `#3b82f6` <br> `#60a5fa` | 滑块维持活力蓝 |
| **QTabWidget::pane** | `background` <br> `border` | `#ffffff` <br> `1px solid #cbd5e1` | 标签页面包围盒为白底 |
| **QTabBar::tab** | 未选中: `background`/`color` <br> 选中: `background`/`color` | 未选中: `#f1f5f9` / `#64748b` <br> 选中: `#ffffff` / `#1e293b` | 标签选项卡在选中和非选中状态下具有显著的色调与粗细区别 |
| **QPlainTextEdit** *(日志)* | `background-color` <br> `color` | `#f8fafc` (浅灰色) <br> `#334155` | 日志区域背景稍暗，以区别于主表格 |

## 2. 系统日志配色调整 (对比度优化)

在亮色主题下，控制台的彩色 HTML 日志必须进行相应的色值加深调整，以确保在白底上的可读性：

- **SYSTEM (系统信息)**：改用深紫色 `#7c3aed`（原为紫色 `#a855f7`）。
- **HASH (哈希碰撞)**：改用深红色 `#b91c1c`（原为亮红 `#ef4444`）。
- **HEAP (交换事件)**：改用深琥珀色 `#d97706`（原为黄色 `#fbbf24`）。
- **HEAP (替换事件)**：改用深蓝色 `#1d4ed8`（原为亮蓝 `#3b82f6`）。
- **HEAP (其他事件)**：改用森林深绿 `#047857`（原为亮绿 `#10b981`）。

这些改动主要在 [mainwindow.cpp](file:///d:/short_videoTOP/mainwindow.cpp#L456-L480) 的 `MainWindow::appendLog()` 函数中实施。

## 3. `HeapVisualWidget` 可视化组件调整

`HeapVisualWidget` 采用 QPainter 手绘二叉树。为了实现白色主题，其内部 `paintEvent` 颜色常量全部替换：

- **背景填充**：由 `#1e1e24` 改为 `#ffffff`。
- **“暂无排行数据”文本**：由 `#a1a1aa` 改为 `#64748b`。
- **父子节点连线**：由 `#4b5563` 改为 `#cbd5e1`（更细、更浅，减轻杂乱感）。
- **节点填充色与文字色**：
  - 堆顶节点：填充 `#d97706`（金橙色），边框 `#b45309` (3px)，文字保持白色 `Qt::white`（在深金黄色背景下清晰）。
  - 最小值节点：填充 `#dc2626`（深红色），边框 `#991b1b` (3px)，文字保持白色 `Qt::white`。
  - 活跃替换节点：填充带有渐变的深红，边框金黄色 `#fbbf24`。
  - 其他节点：填充 `#2563eb`（明蓝色），边框 `#1d4ed8` (2px)，文字保持白色 `Qt::white`。
- **图例及其他标注**：画笔颜色改为 `#1e293b`（原为白色 `Qt::white`，会导致在白底上看不见）。

## 4. `HashVisualWidget` 可视化组件调整

`HashVisualWidget` 同样采用 QPainter 手绘。更改如下：

- **背景填充**：由 `#1e1e24` 改为 `#ffffff`。
- **“暂无全量视频哈希数据”文本**：由 `#a1a1aa` 改为 `#64748b`。
- **顶部统计文本色**：由 `Qt::white` 改为 `#1e293b`。
- **哈希桶框**：
  - 背景：由 `#374151` 改为 `#f1f5f9`。
  - 边框：由 `#9ca3af` 改为 `#cbd5e1`。
  - 文字色：由 `Qt::white` 改为 `#334155`。
- **连接线与箭头**：由 `#a1a1aa` 改为 `#94a3b8`。
- **冲突链表节点**：
  - **在堆中**的节点：背景改为浅绿色 `#d1fae5`（原为 `#065f46`），边框改为深绿色 `#10b981`，文字色改为 `#065f46`（原为 `Qt::white`）。
  - **不在堆中**的节点：背景改为浅灰色 `#f8fafc`（原为 `#1f2937`），边框改为深灰色 `#cbd5e1`，文字色改为 `#334155`（原为 `Qt::white`）。
  - 省略号文字 `...`：由 `Qt::white` 改为 `#64748b`。

## 5. 验证标准

1. 界面所有文字均能清晰看清，尤其是可视化图形底部的文字和图例，必须彻底告别任何硬编码的 `Qt::white`。
2. 表格与各个输入框底色全部变为明亮白底，与灰色/蓝色背景层次分明。
3. 重新构建并运行，确认在白色主题下二叉堆的动画演示、哈希表链表的颜色显示完全正常且视觉美观。

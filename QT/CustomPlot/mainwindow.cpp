#include "mainwindow.h"
#include "qcustomplot.h"

#include <QTimer>
#include <QToolBar>
#include <QAction>
#include <QMouseEvent>
#include <QRandomGenerator>

// ============================================================
// 构造函数：搭建界面骨架 + 启动两个定时器
// ============================================================
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 1. 创建绘图控件并铺满中央区域
    m_plot = new QCustomPlot(this);
    setCentralWidget(m_plot);

    // 2. 主窗口深色背景（大屏项目可换成 QPalette 设置背景图）
    setStyleSheet("QMainWindow { background-color: #1E1E2E; }");

    // 3. 集中配置图表的样式、坐标轴、曲线、图例、交互等
    setupPlot();

    // 4. 采集定时器：200ms = 5 Hz
    //    真实项目中把 onSampleTimer 换成串口/网络的数据回调即可
    m_sampleTimer = new QTimer(this);
    connect(m_sampleTimer, &QTimer::timeout, this, &MainWindow::onSampleTimer);
    m_sampleTimer->start(200);

    // 5. 界面刷新定时器：50ms = 20 Hz
    //    采集和界面分开的好处：采集频率低不影响画面流畅度
    m_uiTimer = new QTimer(this);
    connect(m_uiTimer, &QTimer::timeout, this, &MainWindow::onUiTimer);
    m_uiTimer->start(50);

    // 6. 鼠标移动 → 游标读数
    connect(m_plot, &QCustomPlot::mouseMove, this, &MainWindow::onMouseMove);

    // ============ 工具栏 ============
    QToolBar *tb = addToolBar("操作");
    tb->setStyleSheet("QToolBar { background: #2A2A35; color: white; }");

    // 「清空」：把两条曲线的数据全部擦掉
    QAction *actClear = tb->addAction("清空");
    connect(actClear, &QAction::triggered, this, [this] {
        m_plot->graph(0)->data()->clear();
        m_plot->graph(1)->data()->clear();
        m_plot->replot();
    });

    // 「暂停」：勾选后停止采集和滚动（数据不动，画面冻结）
    QAction *actPause = tb->addAction("暂停");
    actPause->setCheckable(true); // 变成可勾选按钮
    connect(actPause, &QAction::toggled, this, [this](bool on) { m_paused = on; });

    // 「导出 PNG」：把当前画面保存成 1600x900 的图片
    QAction *actSave = tb->addAction("导出 PNG");
    connect(actSave, &QAction::triggered, this, [this] {
        m_plot->savePng("env_chart.png", 1600, 900);
    });
}

// ============================================================
// 图表初始化：所有样式设置都集中在这里，便于统一调整主题
// ============================================================
void MainWindow::setupPlot()
{
    // ---------- 1. 整体背景与标题 ----------
    // 背景透明，让主窗口的深色底透出来，视觉更统一
    m_plot->setBackground(QBrush(Qt::transparent));

    // 在绘图区上方插入一行放标题（QCustomPlot 布局是网格化的）
    m_plot->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(
        m_plot, "环境监测 · 温度 / 湿度实时曲线",
        QFont("Microsoft YaHei", 13, QFont::Bold));
    title->setTextColor(Qt::white);                 // 深色底必须配白字
    title->setMargins(QMargins(0, 6, 0, 10));       // 上下留白
    m_plot->plotLayout()->addElement(0, 0, title);

    // ---------- 2. 统一深色轴线样式 ----------
    QPen axisPen(Qt::white);                                  // 轴线白色
    QPen gridPen(QColor(255, 255, 255, 40), 1, Qt::DashLine); // 半透明虚线网格

    // 默认的 X 轴和左 Y 轴统一设置（右轴在第5步单独设置）
    QList<QCPAxis*> defaultAxes = {m_plot->xAxis, m_plot->yAxis};
    for (QCPAxis *ax : defaultAxes) {
        ax->setBasePen(axisPen);                    // 轴线颜色
        ax->setTickPen(axisPen);                    // 主刻度线
        ax->setSubTickPen(axisPen);                 // 次刻度线
        ax->setTickLabelColor(Qt::white);           // 刻度数字白色
        ax->setLabelColor(Qt::white);               // 轴标题白色
        ax->grid()->setPen(gridPen);                // 网格线样式
        ax->grid()->setZeroLinePen(Qt::NoPen);      // 去掉 0 刻度的粗黑线
    }

    // ---------- 3. 时间轴（X 轴显示 hh:mm:ss） ----------
    QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
    dateTicker->setDateTimeFormat("hh:mm:ss");
    dateTicker->setDateTimeSpec(Qt::LocalTime);     // 用本地时区
    m_plot->xAxis->setTicker(dateTicker);
    m_plot->xAxis->setLabel("时间");
    m_plot->xAxis->setTickLabelRotation(-30);       // 倾斜 30° 防重叠
    m_plot->xAxis->setTickLabelFont(QFont("Microsoft YaHei", 8));

    // ---------- 4. 温度曲线（绑定左 Y 轴） ----------
    m_plot->addGraph();                       // graph(0) = 温度
    QCPGraph *tempG = m_plot->graph(0);
    tempG->setName("温度 (℃)");
    tempG->setPen(QPen(QColor("#FF5722"), 2));  // 橙色曲线
    // 散点：每隔 4 个点画一个圆点，避免点太密糊成一片
    tempG->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssDisc, QColor("#FF5722"), 5));
    tempG->setScatterSkip(4);
    // 曲线下方半透明填充，增加视觉冲击力（大屏常用）
    tempG->setBrush(QBrush(QColor(255, 87, 34, 30)));

    m_plot->yAxis->setLabel("温度 (℃)");
    m_plot->yAxis->setRange(10, 40);            // 固定温度量程
    m_plot->yAxis->setLabelFont(QFont("Microsoft YaHei", 9));
    m_plot->yAxis->setTickLabelFont(QFont("Microsoft YaHei", 8));

    // ---------- 5. 湿度曲线（绑定右侧新增轴） ----------
    // 双 Y 轴：温度用左轴，湿度用右轴，量程互不干扰
    QCPAxis *humAxis = m_plot->axisRect()->addAxis(QCPAxis::atRight);
    humAxis->setLabel("湿度 (%RH)");
    humAxis->setVisible(true);
    humAxis->setRange(20, 100);                 // 湿度量程
    humAxis->setLabelFont(QFont("Microsoft YaHei", 9));
    humAxis->setTickLabelFont(QFont("Microsoft YaHei", 8));
    // 右轴整体用青色，和湿度曲线颜色呼应
    humAxis->setBasePen(QPen(QColor("#00E5FF")));
    humAxis->setTickPen(QPen(QColor("#00E5FF")));
    humAxis->setSubTickPen(QPen(QColor("#00E5FF")));
    humAxis->setTickLabelColor(QColor("#00E5FF"));
    humAxis->setLabelColor(QColor("#00E5FF"));
    humAxis->grid()->setPen(gridPen);           // 右轴也画网格（与左轴重叠，视觉上更整齐）

    m_plot->addGraph();                         // graph(1) = 湿度
    QCPGraph *humG = m_plot->graph(1);
    humG->setName("湿度 (%RH)");
    humG->setValueAxis(humAxis);                // ★ 关键：把曲线绑到右轴
    humG->setPen(QPen(QColor("#00E5FF"), 2));   // 青色曲线
    humG->setBrush(QBrush(QColor(0, 229, 255, 30))); // 青色半透明填充

    // ---------- 6. 图例（深色玻璃风，放左上角） ----------
    m_plot->legend->setVisible(true);
    m_plot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop | Qt::AlignLeft);
    m_plot->legend->setBrush(QBrush(QColor(0, 0, 0, 120))); // 半透明黑底
    m_plot->legend->setBorderPen(QPen(Qt::white));          // 白色描边
    m_plot->legend->setTextColor(Qt::white);
    m_plot->legend->setFont(QFont("Microsoft YaHei", 9));

    // ---------- 7. 鼠标交互 ----------
    // 支持拖动、滚轮缩放、选中曲线
    m_plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    // 但只允许水平方向拖动/缩放，防止用户把 Y 轴拖乱
    m_plot->axisRect()->setRangeDrag(Qt::Horizontal);
    m_plot->axisRect()->setRangeZoom(Qt::Horizontal);
    // 拖动时关闭抗锯齿，降低 CPU 占用（松手后恢复精细渲染）
    m_plot->setNoAntialiasingOnDrag(true);

    // ---------- 8. 鼠标读数：游标 + 气泡 ----------
    // 游标：跟着鼠标在温度曲线上滑动的橙色圆点
    m_tracer = new QCPItemTracer(m_plot);
    m_tracer->setGraph(tempG);                       // 绑定温度曲线
    m_tracer->setStyle(QCPItemTracer::tsCircle);     // 圆形
    m_tracer->setSize(9);
    m_tracer->setPen(QPen(Qt::white, 1));            // 白边更醒目
    m_tracer->setBrush(QBrush(QColor("#FF5722")));   // 橙色实心

    // 气泡：右上角固定位置的文本框，显示时间/温度/湿度
    m_readout = new QCPItemText(m_plot);
    // 用「轴矩形比例」定位：0.97, 0.08 表示靠右上，随窗口缩放自适应
    m_readout->position->setType(QCPItemPosition::ptAxisRectRatio);
    m_readout->position->setCoords(0.97, 0.08);
    m_readout->setPositionAlignment(Qt::AlignTop | Qt::AlignRight);
    m_readout->setText("移动鼠标查看数值");           // 初始提示文字
    m_readout->setFont(QFont("Microsoft YaHei", 9));
    m_readout->setColor(Qt::white);
    m_readout->setBrush(QBrush(QColor(0, 0, 0, 180)));// 半透明黑底
    m_readout->setPadding(QMargins(8, 4, 8, 4));
    m_readout->setPen(Qt::NoPen);                    // 不要边框

    // 设置初始 X 轴范围：[当前时间-60秒, 当前时间]
    double now = QCPAxisTickerDateTime::dateTimeToKey(QDateTime::currentDateTime());
    m_plot->xAxis->setRange(now - m_windowSec, now);

    m_plot->replot(); // 首次绘制
}

// ============================================================
// 数据追加：所有数据（模拟 or 真实）最终都汇到这里
// ============================================================
void MainWindow::appendSample(double temperature, double humidity)
{
    if (m_paused) return; // 暂停时不接收新数据

    // 把当前时间转成 QCustomPlot 的 key（本质是 msecs since epoch / 1000.0）
    double now = QCPAxisTickerDateTime::dateTimeToKey(QDateTime::currentDateTime());
    m_plot->graph(0)->addData(now, temperature);
    m_plot->graph(1)->addData(now, humidity);

    // ★ 内存管理关键：只保留窗口外的 1 秒余量
    //   多留 1 秒是为了窗口滚动时左侧曲线不会出现"断头"
    m_plot->graph(0)->data()->removeBefore(now - m_windowSec - 1);
    m_plot->graph(1)->data()->removeBefore(now - m_windowSec - 1);

    // 记录最新值，供模拟数据使用
    m_lastTemp = temperature;
    m_lastHum  = humidity;
}

// ============================================================
// 模拟采集：真实项目中删掉本函数，改用串口/网络回调
// ============================================================
void MainWindow::onSampleTimer()
{
    // 用随机游走模拟温湿度变化：每次在上一值基础上随机 ±0.25℃ 左右
    m_lastTemp += (QRandomGenerator::global()->bounded(100) - 50) / 200.0;
    m_lastTemp  = qBound(15.0, m_lastTemp, 40.0);   // 限制在 15~40℃
    m_lastHum  += (QRandomGenerator::global()->bounded(100) - 50) / 150.0;
    m_lastHum   = qBound(30.0, m_lastHum, 90.0);    // 限制在 30~90%RH
    appendSample(m_lastTemp, m_lastHum);
}

// ============================================================
// 界面刷新：让 X 轴窗口平滑右移，实现滚动效果
// ============================================================
void MainWindow::onUiTimer()
{
    if (m_paused) return;

    // 每 50ms 把 X 轴范围刷新为 [now-60s, now]
    // 因为采集是 200ms 一次，曲线会“走一步停一下”，
    // 而 X 轴 20Hz 平移让整体观感是平滑滚动的
    double now = QCPAxisTickerDateTime::dateTimeToKey(QDateTime::currentDateTime());
    m_plot->xAxis->setRange(now - m_windowSec, now);

    // rpQueuedReplot：合并多次 replot 请求，避免高频重绘拖垮 CPU
    m_plot->replot(QCustomPlot::rpQueuedReplot);
}

// ============================================================
// 鼠标移动：把屏幕 X 坐标换算成时间 key，再查温湿度
// ============================================================
void MainWindow::onMouseMove(QMouseEvent *e)
{
    if (m_plot->graph(0)->data()->isEmpty()) return; // 没数据就跳过

    // 像素坐标 → 时间 key
    double key = m_plot->xAxis->pixelToCoord(e->pos().x());

    // ★ 把 key 限制在已有数据范围内，
    //   否则鼠标移出数据区时游标会"飞出画面"
    auto d = m_plot->graph(0)->data();
    double first = d->constBegin()->key;
    double last  = (d->constEnd() - 1)->key;
    key = qBound(first, key, last);

    // 让游标跳到该时间点的温度值上
    m_tracer->setGraphKey(key);
    m_tracer->updatePosition();

    // 时间 key → 可读字符串
    QString t = QDateTime::fromMSecsSinceEpoch(qint64(m_tracer->position->key() * 1000))
                    .toString("hh:mm:ss");

    // 查湿度：用 findBegin 找最接近该时间的点
    // （温度由 tracer 直接给出，湿度要自己查 graph(1)）
    bool found;
    double humValue = m_plot->graph(1)->data()->valueRange(found).lower; // 兜底值
    auto it = m_plot->graph(1)->data()->findBegin(key, true);
    if (it != m_plot->graph(1)->data()->constEnd()) {
        humValue = it->value;
    }

    // 更新气泡文字
    m_readout->setText(QString("%1\n温度 %2 ℃\n湿度 %3 %RH")
                       .arg(t)
                       .arg(m_tracer->position->value(), 0, 'f', 1) // 温度保留1位小数
                       .arg(humValue, 0, 'f', 1));                  // 湿度保留1位小数

    m_plot->replot(QCustomPlot::rpQueuedReplot);
}

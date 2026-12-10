#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDateTime>

// 前置声明，减少头文件依赖，加快编译
class QCustomPlot;      // 绘图控件主类
class QCPItemTracer;    // 游标（跟随鼠标的小圆点）
class QCPItemText;      // 文本标注（显示读数气泡）
class QTimer;           // 定时器
class QMouseEvent;      // 鼠标事件

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

public slots:
    // ===== 外部数据入口 =====
    // 串口解析完、网络收到包、Modbus 读到寄存器……都调用这个函数喂数据
    // 这样模拟数据和真实数据可以无缝切换
    void appendSample(double temperature, double humidity);

private slots:
    void onSampleTimer();              // 模拟采集定时器（真实项目里删掉）
    void onUiTimer();                  // 界面刷新 / 滚动窗口
    void onMouseMove(QMouseEvent *e);  // 鼠标移动 → 显示游标读数

private:
    void setupPlot();                  // 集中初始化图表样式（构造里调用一次）

    QCustomPlot   *m_plot        = nullptr;  // 绘图控件
    QTimer        *m_sampleTimer = nullptr;  // 采集定时器（5 Hz）
    QTimer        *m_uiTimer     = nullptr;  // 界面定时器（20 Hz）
    QCPItemTracer *m_tracer      = nullptr;  // 游标圆点
    QCPItemText   *m_readout     = nullptr;  // 读数气泡

    bool   m_paused   = false;  // 暂停标志（暂停时既不采集也不滚动）
    double m_lastTemp = 25.0;   // 上一次温度值（模拟数据用，也是真实数据的初值）
    double m_lastHum  = 55.0;   // 上一次湿度值
    const int m_windowSec = 60; // 可视窗口宽度：60 秒
};

#endif

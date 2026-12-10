# 📌 工业级 2D 绘图控件：QCustomPlot 实战指南

**📂 项目路径**：`QT/CustomPlot`

**🎯 项目背景：**
`QCustomPlot` 是 Qt 生态中最强大的第三方 2D 绘图控件之一，广泛应用于工业上位机、实时数据采集（温湿度、电压波形）、科学计算等领域。本项目系统梳理了 QCustomPlot 的核心架构、多轴联调、动态波形优化及工程集成避坑指南。

> 💡 **注意**：QCustomPlot 默认采用 **GPL 协议**，闭源商用需购买商业授权。

## 🌍 一、典型使用场景

1. **实时数据监控（示波器）**：高频采集传感器数据，动态绘制滚动波形。
2. **科学数据分析**：绘制折线图、散点图、柱状图、热力图。
3. **金融 K 线图**：借助 `QCPFinancial` 绘制股票 OHLC 数据。

## 🏗️ 二、核心架构与类层次拆解

QCustomPlot 的架构极其严谨，理解了下面这几个类，基本就能掌控全局：

| 类名                                  | 角色定位                                                     |
| ------------------------------------- | ------------------------------------------------------------ |
| **`QCustomPlot`**                     | 顶层控件，继承自 QWidget，管理所有图层、布局、交互、重绘。   |
| **`QCPLayoutGrid` / `QCPLayoutInse`** | 布局系统，控制元素位置                                       |
| **`QCPAxisRect`**                     | 绘图矩形区域（默认 1 个），可创建多个区域实现子图。          |
| **`QCPAxis`**                         | 坐标轴。默认四条：`xAxis`（底）、`yAxis`（左）、`xAxis2`（顶）、`yAxis2`（右）。 |
| **`QCPGraph`**                        | 最常用的数据绘图类（折线/散点/填充），通过 `addGraph()` 快捷创建。 |
| **`QCPLegend`**                       | 图例，显示每条曲线的名称与颜色。                             |
| **`QCPLayer`**                        | 图层。默认绘制顺序：`background → grid → main → axes → legend → overlay`。 |
| **`QCPAbstractItem`**                 | 装饰项（箭头、文字标注），不绑定数据，可随缩放拖拽自动移动。 |

擅长的事情

| 能力                     | 说明                                                         |
| ------------------------ | ------------------------------------------------------------ |
| 折线 / 散点曲线          | 十万级数据点仍可流畅拖动缩放（内置自适应采样）               |
| 实时曲线                 | 定时器推数据 + 滚动窗口，做传感器、示波器界面非常合适        |
| 柱状图 / 堆叠柱 / 分组柱 | `QCPBars` + `QCPBarsGroup`                                   |
| K 线图                   | `QCPFinancial`，支持蜡烛图与 OHLC 两种样式                   |
| 箱线图 / 统计图          | `QCPStatisticalBox`                                          |
| 热力图 / 频谱图 / 等高线 | `QCPColorMap` + `QCPColorScale`                              |
| 误差棒                   | `QCPErrorBars`                                               |
| 参数曲线 / 闭合曲线      | `QCPCurve`                                                   |
| 图上的任意注释           | `QCPItemText / Line / Rect / Ellipse / Pixmap / Bracket / Tracer` |
| 多坐标系                 | 一个控件里放多个 `QCPAxisRect`，各自独立缩放                 |
| 导出                     | PNG / JPG / BMP / PDF（矢量），支持打印                      |

**和 Qt Charts、Qwt 怎么选**

| 维度             | QCustomPlot                | Qt Charts                    | Qwt             |
| ---------------- | -------------------------- | ---------------------------- | --------------- |
| 授权             | GPLv3 或购买商业授权       | LGPLv3 / 商业（Qt 官方模块） | LGPL（Qwt 6）   |
| 集成方式         | 两个源文件，拷进工程       | `QT += charts`，装 Qt 时自带 | 需编译库        |
| 性能（大数据量） | 很强，自适应采样           | 一般，万点以上明显吃力       | 强              |
| 定制自由度       | 极高（几乎每个像素都能改） | 中等（走 theme）             | 高，但 API 较老 |
| 文档友好度       | 官方 demo 极多，教程清晰   | 官方文档规范                 | 文档偏少        |
| QML              | 不支持（纯 Widgets）       | 支持                         | 不支持          |

**结论**：桌面 / 嵌入式 Linux 的 C++ Widgets 上位机，优先 QCustomPlot；只有做 QML 界面时才考虑 Qt Charts。

**为什么"单文件"对嵌入式特别友好**

这一点对（i.MX6ULL + Qt Embedded 方向）价值很大：交叉编译 Qt 应用到 ARM 板时，第三方库最麻烦的就是"宿主机编译一份 .so、目标机再放一份 .so、版本还得对上"。QCustomPlot 没有这个问题——它只是一个 `.cpp`，跟着你的工程一起被 arm-linux-gnueabihf-g++ 编译进去，产物是单一可执行文件，部署时不用带任何额外动态库。

唯一的额外依赖是 Qt 自己的 `printsupport` 模块（因为导出 PDF 用到 `QtPrintSupport`）。

## 🛠️ 三、工程集成方式

1. **源码引入（最简单）**：将 `qcustomplot.h` 和 `qcustomplot.cpp` 直接加入 Qt 工程，`.pro` 文件加入 `QT += core gui widgets`。
   - 首先，去[官网](https://www.qcustomplot.com/index.php/download)下载最新版本的源码，注意是`QCustomPlot.tar.gz`这个文件，里面包含源码和示例。实际上，我们只需要`qcustomplot.h`和`qcustomplot.cpp`这两个源文件。![image-20261208200410849](assets/image-20261208200410849.png)
   - 将这两个文件放在项目中即可
2. **编译为动态库**：编译时定义 `DEFINES += QCUSTOMPLOT_COMPILE_LIBRARY`，使用时定义 `QCUSTOMPLOT_USE_LIBRARY`。
3. **OpenGL 加速（可选）**：`.pro` 加入 `DEFINES += QCUSTOMPLOT_USE_OPENGL`，并调用 `customPlot->setOpenGl(true)`，大幅提升高帧率波形的流畅度。

## 💻 四、最小可运行示例

把 `QCustomPlot` 当成普通 `QWidget` 用就行。下面这个 `main.cpp` 不依赖 .ui 文件，直接跑：

```C
#include "customplot.h"

#include <QApplication>
#include "qcustomplot.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 1.顶层控件，就是个QWidget
    QCustomPlot plot;
    // 2.准备数据
    QVector<double> x(101),y(101);
    for(int i = 0;i < 101;i++){
        x[i] = i / 50.0 - 1;    // -1...1
        y[i] = x[i] * x[i] * x[i]; // y = x^3
    }
    // 3.加一条曲线（QCPGraph），返回指针
    plot.addGraph();
    plot.graph(0)->setData(x,y);// 4.放数据
    plot.graph(0)->setName("y = x^3");
    // 5.设置坐标轴范围
    plot.xAxis->setLabel("x");
    plot.yAxis->setLabel("y");
//    plot.xAxis->setRange(-1,1);
//    plot.yAxis->setRange(-1,1);
    plot.rescaleAxes();               // 或者让轴自动贴合数据
    // 6. 允许拖动和滚轮缩放
    plot.setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    // 7.重绘（必须调用，否则一片空白）
    plot.replot();
    plot.show();

//    CustomPlot w;
//    w.show();
    return a.exec();
}

```

<img src="assets/image-20261208221327716.png" alt="image-20261208221327716" style="zoom:80%;" />

<img src="assets/image-20261208221342789.png" alt="image-20261208221342789" style="zoom:80%;" />

 逐行讲解（这几行就是全部核心）

1. `QCustomPlot plot;` —— 它直接继承 `QWidget`，没有任何特殊初始化。
2. `plot.addGraph()` —— 新建一条 `QCPGraph`（折线图元）并返回它的指针，内部挂在默认坐标轴上。第 0 条用 `plot.graph(0)` 取回。
3. `setData(x, y)` —— 一次性替换全部数据，内部会自动排序、去重、建索引。**这是最快的灌数据方式**。
4. `setName()` —— 这个名字会显示在图例里（图例默认开启）。
5. `setRange(lower, upper)` —— 坐标轴显示区间。**不设范围时默认是 0..5**，你的数据在 1000 附近就会"什么都看不到"，这是第二大常见坑。
6. `setInteractions(...)` —— 打开内置交互。不设置的话，鼠标拖动、滚轮都没反应。
7. `replot()` —— QCustomPlot **不会**在你改完数据后自动重绘（只有窗口尺寸变化、用户拖动缩放时会自动重绘）。所以：改数据 → 改样式 → `replot()`。

在 Qt Designer 里用

两种做法，任选：

- **提升法（推荐）**：在 `.ui` 里拖一个 `QWidget`，右键 → "提升为..." → 类名填 `QCustomPlot`，头文件填 `qcustomplot.h`。之后 `ui->widget` 就能当 `QCustomPlot*` 用（记得 `#include "qcustomplot.h"`）。
- **代码法**：在构造函数里 `m_plot = new QCustomPlot(this);`，再塞进某个 layout。

## 📕五、对象模型

初学者 90% 的困惑来自"我 new 出来的东西到底挂在哪儿、谁负责 delete、为什么它不显示"。先把结构记住。

### 1.包含关系

```
QCustomPlot（QWidget，整个控件）
└── plotLayout()            QCPLayoutGrid —— 整个控件的"排版表格"
    ├── (0,0) QCPTextElement        标题（可选）
    ├── (1,0) QCPAxisRect           坐标系矩形（默认有 1 个，可以有多个）
    │   ├── axis(atBottom)  → xAxis    下轴（key 轴）
    │   ├── axis(atLeft)    → yAxis    左轴（value 轴）
    │   ├── axis(atTop)     → xAxis2   上轴（默认隐藏）
    │   ├── axis(atRight)   → yAxis2   右轴（默认隐藏）
    │   ├── QCPAbstractPlottable ...   曲线/柱/K线/热力图等（可以多条，共用这套轴）
    │   ├── QCPAbstractItem ...        注释、箭头、游标、矩形框等
    │   ├── insetLayout()              内嵌布局（图例 legend 默认放在这里）
    │   │   └── QCPLegend
    │   └── QCPColorScale              色标（热力图用，可选）
    └── (0,1) QCPColorScale            也可以放在外层表格里
```

一句话总结：**控件 → 排版表格 → 坐标系矩形 → 轴 + 图元 + 装饰 + 图例**。

### 2.key / value 而不是 x / y

QCustomPlot 故意不用 "x 轴 / y 轴" 的叫法，而用 **key 轴（定义域）** 和 **value 轴（值域）**：

- 一条曲线的每个点是一个 `(key, value)`；
- key 轴可以是水平的，也可以是垂直的（比如横向条形图，key 就是竖轴）；
- 一个 `QCPGraph` 绑定了"哪个 key 轴 + 哪个 value 轴"，所以同一个坐标系里可以出现**两条纵轴**（左边温度、右边湿度），它们共享同一个横轴。

理解这一点，双 Y 轴、多坐标系这些就都不难了。

### 3.往图上加东西的三条路径

| 想加的东西                                            | 做法                                                         |
| ----------------------------------------------------- | ------------------------------------------------------------ |
| 折线 / 散点                                           | `plot->addGraph()`，然后用 `plot->graph(i)` 取               |
| 其他图元（柱、K线、热力图、箱线图、误差棒、参数曲线） | `new QCPBars(xAxis, yAxis);` 然后 `plot->addPlottable(bars);` |
| 注释类（文字、箭头、矩形、游标）                      | `new QCPItemText(plot);` —— 构造时传 plot 就会自动挂上，无需 add |

### 4.内存所有权（别乱 delete）

- `addGraph()` / `addPlottable()` / `new QCPItem*(plot)` 创建的对象，**所有权归 QCustomPlot**，控件析构时会一起删。你只需要保存裸指针用于后续修改，**不要 delete**。
- 想删掉某条曲线：`plot->removeGraph(0)` 或 `plot->removePlottable(g)`；删注释：`plot->removeItem(item)`。
- `removeGraph` 之后，后面 graph 的下标会前移，所以按指针删更安全。
- 图例项、坐标轴同理，都由父对象管理。

### 5.重绘机制（必须理解的性能点）

`replot()` 有几种模式：

| 模式                                 | 含义                                           | 场景                                         |
| ------------------------------------ | ---------------------------------------------- | -------------------------------------------- |
| `QCustomPlot::rpImmediate`           | 立刻同步重绘                                   | 需要马上出图（少用）                         |
| `QCustomPlot::rpQueuedReplot`        | 标记"需要重绘"，本次事件循环结束时合并只绘一次 | **高频刷新首选**，可以把一帧内的多次请求合并 |
| `QCustomPlot::rpRefreshHint`（默认） | 由控件根据内部状态决定                         | 普通场景                                     |
| `QCustomPlot::rpRenderHint`          | 只保证渲染结果正确，不保证立刻                 | 批量修改后                                   |

高频场景写法：

```cpp
for (int i = 0; i < 100; ++i)
    plot->graph(0)->addData(x, y);      // 100 次数据修改
plot->replot(QCustomPlot::rpQueuedReplot);   // 只重绘 1 次
```

注意：`addData` 一次一次调用本身也有成本（要维持有序容器），批量场景请用 `setData(keys, values)` 或 `data()->add(QVector<QCPGraphData>)`。

## 🟪六、坐标轴（QCPAxis）全解

### 1.范围控制

```
plot->xAxis->setRange(0, 10);                    // 最常用
plot->xAxis->setRange(QCPRange(0, 10));          // 等价
plot->xAxis->setRangeLower(0);                   // 只改下界
plot->xAxis->setRangeUpper(10);
plot->xAxis->scaleRange(2.0, plot->xAxis->range().center());  // 以中心缩放 2 倍
plot->xAxis->moveRange(1.0);                     // 整体平移（向右移动1个位置）

plot->graph(0)->rescaleAxes();                   // 让坐标轴贴合这条曲线的数据
plot->graph(0)->rescaleValueAxis(true);          // 只缩放纵轴，true = 只放大不缩小
plot->yAxis->rescale();                          // 让轴适应所有图元
plot->rescaleAxes();                             // 全部图元一起适配
```

`rescaleAxes()` 内部会留一点边距（默认 5%），比手动算 min/max 省事。

### 2.刻度系统：Ticker 家族（2.x 的核心机制）

在 1.x 时代用 `axis->setTickStep()`、`setAutoTickCount()` 之类散装 API。2.x 把它们统一成"刻度生成器"（ticker），每种轴行为对应一个类：

| Ticker 类               | 用途                       | 关键 API                                                     |
| ----------------------- | -------------------------- | ------------------------------------------------------------ |
| `QCPAxisTicker`         | 普通线性数值轴（默认）     | `setTickCount(n)`、`setTickStepStrategy(...)`、`setTickOrigin(v)` |
| `QCPAxisTickerFixed`    | 固定步长                   | `setTickStep(step)`、`setScaleStrategy(ssMultiplicative/ssAdditive)` |
| `QCPAxisTickerText`     | 文字型刻度（类别轴）       | `addTick(coord, "标签")`                                     |
| `QCPAxisTickerDateTime` | 时间轴（key = Unix 秒）    | `setDateTimeFormat("hh:mm:ss")`、`setDateTimeSpec(Qt::LocalTime)` |
| `QCPAxisTickerTime`     | 相对时间轴（秒 → "12:34"） | `setTimeFormat("%m:%s")`                                     |
| `QCPAxisTickerLog`      | 对数轴                     | `setLogBase(10)`                                             |
| `QCPAxisTickerPi`       | 以 π 为单位的刻度          | `setPiSymbol("π")`                                           |

装到轴上：

```C
QSharedPointer<QCPAxisTickerFixed> fixedTicker(new QCPAxisTickerFixed);
fixedTicker->setTickStep(1.0);                     // 每 1 一格
fixedTicker->setTickStepStrategy(QCPAxisTicker::tssMeetTickCount);
plot->xAxis->setTicker(fixedTicker);                // 注意是 QSharedPointer，可多轴共享
```

`setTickCount(n)` 只是"期望值"，实际刻度会为了"好看的步长（1/2/5 系列）"做妥协；想强制凑数就设 `tssMeetTickCount`。

```C
QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
dateTicker->setDateTimeFormat("hh:mm:ss");         // 显示格式，同 QDateTime::toString
dateTicker->setDateTimeSpec(Qt::LocalTime);        // 用本地时区（默认 UTC，容易差 8 小时）
plot->xAxis->setTicker(dateTicker);

double now = QCPAxisTickerDateTime::dateTimeToKey(QDateTime::currentDateTime());
plot->graph(0)->addData(now, 23.5);
plot->xAxis->setRange(now - 60, now);              // 只看最近 60 秒
```

常用格式串：`"hh:mm:ss"`、`"MM-dd"`、`"MM-dd hh:mm"`、`"yyyy-MM-dd"`。刻度太挤时，可以按可见范围动态切格式（官方 "Axis Ticker" demo 就是这样做的：范围小于 1 天显示时分秒，大于 1 天显示日期）。

> 时间轴显示差 8 小时 → 99% 是忘了 `setDateTimeSpec(Qt::LocalTime)`。

### 3.双 Y 轴 / 多轴

需求：左边画温度（0~50），右边画湿度（0~100%），共享同一个时间横轴。

```C++
// 1. 在右侧新建一根轴
QCPAxis *humAxis = plot->axisRect()->addAxis(QCPAxis::atRight);
humAxis->setLabel("湿度 (%)");
humAxis->setVisible(true);                 // 新加的轴默认可能是隐藏的
humAxis->setRange(0, 100);

// 2. 让第 1 条曲线用这根轴
plot->graph(1)->setValueAxis(humAxis);     // 关键：把 value 轴换掉
```

如果只是想要"上下左右四条轴都显示"，还有更省事的：

```c
plot->axisRect()->setupFullAxesBox(true);  // 自动显示上/右轴，并让 xAxis2 同步 xAxis 范围
```

注意：`setupFullAxesBox` 适合做"带刻度的边框"，不适合做"两套不同量纲的纵轴"——后者请用 `addAxis()`。

**让两根轴联动**（缩放一个，另一个跟着变）：

```c++
connect(plot->xAxis,  SIGNAL(rangeChanged(QCPRange)),
        plot->xAxis2, SLOT(setRange(QCPRange)));
```

### 4. 数字格式：`gb`、精度、科学计数美化

```C
plot->yAxis->setNumberFormat("gb");      // g = 自动定点/科学；b = beautiful，把 1e6 显示成 1×10⁶
plot->yAxis->setNumberPrecision(3);      // e/f 格式是"小数点后位数"，g 格式是"有效数字位数"
```

`formatCode` 第一个字符同 `QString::number()`：`e` 科学、`f` 定点、`g` 自动。第二个字符 `b` 表示"美化指数"，第三个字符 `c` 表示乘号用叉号（美式）。

### 5.轴的常用样式 API

```c
QCPAxis *ax = plot->xAxis;
ax->setLabel("时间 (s)");
ax->setLabelFont(QFont("Noto Sans CJK SC", 10));
ax->setLabelColor(Qt::black);
ax->setLabelPadding(6);

ax->setTickLabelFont(QFont("Noto Sans CJK SC", 9));
ax->setTickLabelColor(Qt::darkGray);
ax->setTickLabelRotation(0);              // 文字旋转，刻度太挤时用 -45
ax->setTickLabelPadding(4);

ax->setBasePen(QPen(Qt::black));          // 轴线
ax->setTickPen(QPen(Qt::black));           // 主刻度
ax->setSubTickPen(QPen(QColor(120,120,120)));
ax->setTickLength(0, 5);                  // 内长, 外长
ax->setSubTicks(true);
ax->setTicks(true);                       // 是否画刻度线
ax->setTickLabels(true);                  // 是否画刻度文字
ax->setVisible(false);                    // 整根轴（含文字）都藏起来

// 网格
ax->grid()->setVisible(true);
ax->grid()->setPen(QPen(QColor(200,200,200), 1, Qt::DotLine));
ax->grid()->setSubGridVisible(false);
ax->grid()->setZeroLinePen(QPen(Qt::gray));   // 0 值那条线单独加粗
```

### 6.坐标 ↔ 像素互转（做鼠标读数必需）

```c
double x = plot->xAxis->pixelToCoord(pos.x());   // 屏幕像素 → 数据坐标
double y = plot->yAxis->pixelToCoord(pos.y());
QPointF p = plot->coordsToPixels(x, y);          // 反过来：数据坐标 → 像素
```

注意：`pixelToCoord` 里的 `pos` 必须是**相对 QCustomPlot 控件左上角**的坐标（`event->pos()`，不是 `globalPos()`）。


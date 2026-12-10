#include "mainwindow.h"

#include <QApplication>
#include "qcustomplot.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

//    // 1.顶层控件，就是个QWidget
//    QCustomPlot plot;
//    // 2.准备数据
//    QVector<double> x(101),y(101);
//    for(int i = 0;i < 101;i++){
//        x[i] = i / 50.0 - 1;    // -1...1
//        y[i] = x[i] * x[i] * x[i]; // y = x^3
//    }
//    // 3.加一条曲线（QCPGraph），返回指针
//    plot.addGraph();
//    plot.graph(0)->setData(x,y);// 4.放数据
//    plot.graph(0)->setName("y = x^3");
//    // 5.设置坐标轴范围
//    plot.xAxis->setLabel("x");
//    plot.yAxis->setLabel("y");
////    plot.xAxis->setRange(-1,1);
////    plot.yAxis->setRange(-1,1);
//    plot.rescaleAxes();               // 或者让轴自动贴合数据
//    // 6. 允许拖动和滚轮缩放
//    plot.setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
//    // 7.重绘（必须调用，否则一片空白）
//    plot.replot();
//    plot.show();

    MainWindow w;
    w.show();
    return a.exec();
}

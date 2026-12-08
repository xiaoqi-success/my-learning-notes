#ifndef CUSTOMPLOT_H
#define CUSTOMPLOT_H

#include <QWidget>

class CustomPlot : public QWidget
{
    Q_OBJECT

public:
    CustomPlot(QWidget *parent = nullptr);
    ~CustomPlot();
};
#endif // CUSTOMPLOT_H

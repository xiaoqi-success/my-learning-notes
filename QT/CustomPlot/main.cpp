#include "customplot.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    CustomPlot w;
    w.show();
    return a.exec();
}

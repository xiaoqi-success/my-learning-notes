#ifndef FILE_H
#define FILE_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class File; }
QT_END_NAMESPACE

class File : public QMainWindow
{
    Q_OBJECT

public:
    File(QWidget *parent = nullptr);
    ~File();

private:
    Ui::File *ui;
};
#endif // FILE_H

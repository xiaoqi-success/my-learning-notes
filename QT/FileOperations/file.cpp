#include "file.h"
#include "ui_file.h"

File::File(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::File)
{
    ui->setupUi(this);
}

File::~File()
{
    delete ui;
}


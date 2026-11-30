#include "filemanager.h"

#include <QFile>
#include <QTextStream>

FileManager::FileManager(QObject *parent) : QObject(parent)
{

}

// 打开文件
bool FileManager::showOpenFile(const QString &filePath, QString &outText)
{
    if(filePath.isEmpty()){
        return false;
    }
    QFile file(filePath);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)){
        return false; // 打开失败
    }
    QTextStream in(&file);
    in.setCodec("UTF-8");// 明确使用UTF-8解码，不然显示在页面上会乱码
    outText = in.readAll();
    file.close();

    return true;
}

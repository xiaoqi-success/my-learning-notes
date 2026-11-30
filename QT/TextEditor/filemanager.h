#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <QObject>

class FileManager : public QObject
{
    Q_OBJECT
public:
    explicit FileManager(QObject *parent = nullptr);

signals:

public:
    bool showOpenFile(const QString &filePath, QString &outText);

};

#endif // FILEMANAGER_H

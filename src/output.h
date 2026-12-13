#pragma once
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QImage>
#include <QMimeData>
#include <QSaveFile>
#include <QUuid>

inline void publishPrivate(QMimeData *data){
    const QString prefix="application/x-qt-windows-mime;value=\"";
    for(QString key:{"ExcludeClipboardContentFromMonitorProcessing","CanIncludeInClipboardHistory","CanUploadToCloudClipboard"})
        data->setData(prefix+key+"\"",QByteArray(4,0));
    QApplication::clipboard()->setMimeData(data);
}

inline void copyPrivate(const QImage &image){
    auto *data=new QMimeData;
    data->setImageData(image);
    publishPrivate(data);
}
inline void copyPrivate(const QString &color){
    auto *data=new QMimeData;
    data->setText(color);
    publishPrivate(data);
}

class History {
    QDir dir;
public:
    explicit History(QString path):dir(std::move(path)){}
    QStringList files()const{
        QStringList names;
        for(auto &name:dir.entryList({"mochi-*.png"},QDir::Files|QDir::NoSymLinks,QDir::Time)){
            // Only files produced by record() are eligible for pruning.
            if(name.size()!=42 || !name.startsWith("mochi-") || !name.endsWith(".png"))continue;
            bool valid=true;
            for(auto c:name.mid(6,32))if(!QStringLiteral("0123456789abcdef").contains(c)){valid=false;break;}
            if(!valid)continue;
            names<<dir.filePath(name);
        }
        return names;
    }
    bool record(const QImage &image,bool enabled){
        if(!enabled || image.isNull() || !dir.mkpath(".")) return false;
        QSaveFile file(dir.filePath("mochi-"+QUuid::createUuid().toString(QUuid::Id128)+".png"));
        if(!file.open(QIODevice::WriteOnly) || !image.save(&file,"PNG") || !file.commit()) return false;
        for(auto &old:files().mid(20)) QFile::remove(old);
        return true;
    }
    void clear(){for(auto &file:files()) QFile::remove(file);}
};

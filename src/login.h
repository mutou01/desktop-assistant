#pragma once
#include "launcher.h"
#include <QCoreApplication>
#include <QSettings>

class LoginEntry {
    QSettings *store;
    const QString key="Nuomi.Mochi";
public:
    explicit LoginEntry(QSettings *settings):store(settings){}
    QString current()const{
        if(!store)return {};
        store->sync();
        return store->value(key).toString();
    }
    QString command()const{
        return "\""+QDir::toNativeSeparators(QCoreApplication::applicationFilePath())+"\" --login";
    }
    QString executable(const QString &entry)const{
        const auto parts=QProcess::splitCommand(entry);
        if(parts.size()!=2 || parts.last()!="--login" || !localPath(parts.first()))return {};
        const auto file=QDir::fromNativeSeparators(parts.first());
        return file.endsWith("/Mochi.exe",Qt::CaseInsensitive) || entry==command()?file:QString{};
    }
    QString replace(const QString &before,const QString &after){
        if(!store || current()!=before)return "启动项已变更，请重新打开工具箱后再试。";
        if(!before.isEmpty() && executable(before).isEmpty())return "同名启动项被其他程序占用，未修改。";
        if(!after.isEmpty() && (after.size()>260 || executable(after).isEmpty()))
            return "请将糯米放在路径较短的本地目录后再开启自启动。";
        if(after.isEmpty())store->remove(key);
        else store->setValue(key,after);
        if(current()!=after || store->status()!=QSettings::NoError)return "无法更新当前用户的启动项。";
        return {};
    }
};

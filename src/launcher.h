#pragma once
#include "profile.h"
#include <QDir>
#include <QProcess>
#include <QTimer>
#include <windows.h>
#include <tlhelp32.h>

inline bool localPath(QString path) {
    path=QDir::fromNativeSeparators(path);
    if(path.size()<3 || path.mid(1,2)!=":/" || !path[0].isLetter()) return false;
    auto root=QDir::toNativeSeparators(path.left(3)).toStdWString();
    auto type=GetDriveTypeW(root.c_str());
    return type==DRIVE_FIXED || type==DRIVE_REMOVABLE || type==DRIVE_RAMDISK;
}

inline bool running(const QString &file) {
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(snapshot==INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W entry{};
    entry.dwSize=sizeof(entry);
    bool found=false;
    QFileInfo target(file);
    for(BOOL ok=Process32FirstW(snapshot,&entry);ok;ok=Process32NextW(snapshot,&entry)){
        if(target.fileName().compare(QString::fromWCharArray(entry.szExeFile),Qt::CaseInsensitive)) continue;
        HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,entry.th32ProcessID);
        if(!process) continue;
        wchar_t path[32768];
        DWORD size=std::size(path);
        if(QueryFullProcessImageNameW(process,0,path,&size))
            found=QFileInfo(QString::fromWCharArray(path))==target;
        CloseHandle(process);
        if(found) break;
    }
    CloseHandle(snapshot);
    return found;
}

class Launcher : public QObject {
    Scene scene;
    int next=0;
    bool busy=false;
    std::function<void(QString)> report;

    QString launch(const Task &task){
        QFileInfo fi(task.path);
        if(!localPath(task.path) || !fi.exists() || !localPath(fi.canonicalFilePath()))
            return "失败 · 目标不可用";
        if(fi.isDir()){
            if(QProcess::startDetached(qEnvironmentVariable("SystemRoot")+"/explorer.exe",
                                       {QDir::toNativeSeparators(fi.absoluteFilePath())}))
                return "已启动";
        } else if(fi.suffix().compare("exe",Qt::CaseInsensitive)==0) {
            if(task.skip && running(fi.canonicalFilePath())) return "跳过 · 已运行";
            if(QProcess::startDetached(fi.absoluteFilePath(),QProcess::splitCommand(task.args),fi.absolutePath()))
                return "已启动";
        }
        return "失败 · 请检查路径和权限";
    }
    void step(){
        if(next>=scene.items.size()){busy=false;return;}
        Task item=scene.items[next++];
        QTimer::singleShot(item.delay,Qt::PreciseTimer,this,[this,item]{
            QString message=QFileInfo(item.path).fileName()+"  "+launch(item);
            report(message);
            step();
        });
    }
public:
    bool start(const Scene &value,std::function<void(QString)> feedback){
        if(busy || value.items.isEmpty()) return false;
        scene=value; report=std::move(feedback); next=0; busy=true; step();
        return true;
    }
    bool active()const{return busy;}
};

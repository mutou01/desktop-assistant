#pragma once
#include "launcher.h"
#include <QAbstractNativeEventFilter>
#include <QApplication>
#include <QKeySequence>
#include <QSet>

struct Key {
    UINT modifiers=MOD_NOREPEAT,code=0;
    QString id,text;
};
inline QList<Key> shortcuts(const Profile &profile){
    QList<Key> list;
    auto add=[&](QString id,QString text){
        if(text.isEmpty())return;
        Key k;k.id=id;k.text=text;
        QKeySequence seq(text,QKeySequence::PortableText);
        if(seq.count()==1){
            auto c=seq[0];auto mod=c.keyboardModifiers();
            if(mod&Qt::ControlModifier)k.modifiers|=MOD_CONTROL;
            if(mod&Qt::ShiftModifier)k.modifiers|=MOD_SHIFT;
            if(mod&Qt::AltModifier)k.modifiers|=MOD_ALT;
            if(mod&Qt::MetaModifier)k.modifiers|=MOD_WIN;
            int key=c.key();
            if(key>=Qt::Key_F1 && key<=Qt::Key_F11)k.code=VK_F1+key-Qt::Key_F1;
            if((mod&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier)) &&
               ((key>='0' && key<='9')||(key>='A' && key<='Z')))k.code=key;
            if(key==Qt::Key_Print)k.code=VK_SNAPSHOT;
        }
        list<<k;
    };
    add("capture",profile.captureKey);add("pin",profile.pinKey);
    for(auto &scene:profile.scenes)add("scene:"+scene.name,scene.key);
    return list;
}
inline QString validate(const Profile &p){
    QSet<quint64> keys;
    for(auto &key:shortcuts(p)){
        if(!key.code)return key.text+" 无效，请使用带 Ctrl、Alt 或 Win 的字母或数字组合，也可用 F1 至 F11";
        quint64 code=(quint64(key.modifiers)<<32)|key.code;
        if(keys.contains(code))return "快捷键重复  "+key.text;
        keys.insert(code);
    }
    QSet<QString> names;
    for(auto &s:p.scenes){
        if(s.name.trimmed().isEmpty()||names.contains(s.name))return "场景名不能为空或重复";
        names.insert(s.name);
        for(auto &i:s.items)if(!localPath(i.path))return "仅可添加本机程序和文件夹";
    }
    if(!p.skin.isEmpty() && (!localPath(p.skin)||QImage(p.skin).isNull()))return "请选择有效的本地图片";
    return {};
}
class Keys:public QAbstractNativeEventFilter {
    QMap<int,QString> ids;
public:
    std::function<void(QString)> invoke;
    Keys(){qApp->installNativeEventFilter(this);}
    ~Keys(){clear();qApp->removeNativeEventFilter(this);}
    void clear(){for(int id:ids.keys())UnregisterHotKey(nullptr,id);ids.clear();}
    QString bind(const Profile &p){
        clear();int id=200;
        QStringList failed;
        for(auto &k:shortcuts(p)){
            if(k.code && RegisterHotKey(nullptr,++id,k.modifiers,k.code))ids[id]=k.id;
            else failed<<k.text;
        }
        return failed.isEmpty()?QString{}:"快捷键不可用，请在工具箱修改  "+failed.join("、");
    }
    bool nativeEventFilter(const QByteArray &,void *message,qintptr *)override{
        auto m=static_cast<MSG*>(message);
        if(m->message!=WM_HOTKEY || !ids.contains(m->wParam))return false;
        if(invoke)invoke(ids.value(m->wParam));
        return true;
    }
};

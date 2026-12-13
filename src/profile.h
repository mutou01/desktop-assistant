#pragma once
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QPoint>
#include <QDateTime>

struct Task {
    QString path,args;
    int delay=0;
    bool skip=true;
};
struct Scene {
    QString name,key;
    QList<Task> items;
};
struct General {
    enum Mode { Ask, Direct, Automatic };
    QString directory,format="PNG",prefix="mochi";
    Mode mode=Ask;
    int quality=95;
    bool dated=false,notify=true,openFolder=false,sound=false,login=false,hidden=false;
    QString filename(const QDateTime &now)const{
        return prefix+"-"+now.toString("yyyyMMdd-HHmmss")+"."+format.toLower();
    }
    QJsonObject json()const{
        return {{"directory",directory},{"format",format},{"prefix",prefix},{"namingVersion",2},{"mode",int(mode)},
                {"quality",quality},{"dated",dated},{"notify",notify},{"openFolder",openFolder},
                {"sound",sound},{"login",login},{"hidden",hidden}};
    }
    static General read(const QJsonObject &o){
        General g;
        g.directory=o["directory"].toString();
        auto fmt=o["format"].toString();
        if(fmt=="JPG" || fmt=="BMP")g.format=fmt;
        // Older profiles stored the default as a literal. Retain explicit choices made after migration.
        if(o["namingVersion"].toInt()>=2 || o["prefix"].toString()!="糯米")
            g.prefix=o["prefix"].toString(g.prefix);
        int m=o["mode"].toInt();
        if(m==Direct || m==Automatic)g.mode=Mode(m);
        g.quality=qBound(1,o["quality"].toInt(95),100);
        g.dated=o["dated"].toBool();g.notify=o["notify"].toBool(true);
        g.openFolder=o["openFolder"].toBool();g.sound=o["sound"].toBool();
        g.login=o["login"].toBool();g.hidden=o["hidden"].toBool();
        return g;
    }
};
struct Profile {
    General general;
    QList<Scene> scenes;
    QStringList ring={"capture","scenes","pin","settings","history"};
    QString doubleClick="capture", captureKey="Ctrl+Alt+A", pinKey="Ctrl+Alt+P", skin;
    int energy=1;
    bool history=false,smartSelect=true,magnifier=true;
    bool autoDock=true,peekOnHover=true,rememberDock=true;
    QPoint dockEdge;
    QPoint pos={-32000,-32000};

    bool save(const QString &file) const {
        QJsonArray groups;
        for(auto &s:scenes){
            QJsonArray rows;
            for(auto &i:s.items)
                rows.append(QJsonObject{{"path",i.path},{"args",i.args},{"delay",i.delay},{"skip",i.skip}});
            groups.append(QJsonObject{{"name",s.name},{"key",s.key},{"items",rows}});
        }
        const QPoint savedEdge=autoDock && rememberDock?dockEdge:QPoint{};
        QJsonObject o{{"general",general.json()},{"scenes",groups},{"ring",QJsonArray::fromStringList(ring)},
            {"autoDock",autoDock},{"peekOnHover",peekOnHover},{"rememberDock",rememberDock},
            {"dockX",savedEdge.x()},{"dockY",savedEdge.y()},
            {"doubleClick",doubleClick},{"captureKey",captureKey},{"pinKey",pinKey},
            {"energy",energy},{"skin",skin},{"history",history},{"smartSelect",smartSelect},{"magnifier",magnifier},{"x",pos.x()},{"y",pos.y()}};
        QSaveFile f(file);
        auto bytes=QJsonDocument(o).toJson();
        return f.open(QIODevice::WriteOnly) && f.write(bytes)==bytes.size() && f.commit();
    }

    static Profile load(const QString &file) {
        Profile p;
        QFile f(file);
        if(!f.open(QIODevice::ReadOnly)) return p;
        auto o=QJsonDocument::fromJson(f.readAll()).object();
        p.general=General::read(o["general"].toObject());
        for(auto g:o["scenes"].toArray()){
            auto a=g.toObject();
            Scene s{a["name"].toString(),a["key"].toString(),{}};
            for(auto row:a["items"].toArray()){
                auto i=row.toObject();
                s.items.append(Task{i["path"].toString(),i["args"].toString(),
                    qBound(0,i["delay"].toInt(),600000),i["skip"].toBool(true)});
            }
            p.scenes<<s;
        }
        if(o["ring"].isArray()) p.ring=o["ring"].toVariant().toStringList();
        p.doubleClick=o["doubleClick"].toString(p.doubleClick);
        p.captureKey=o["captureKey"].toString(p.captureKey);
        p.pinKey=o["pinKey"].toString(p.pinKey);
        p.energy=qBound(0,o["energy"].toInt(1),2);
        p.autoDock=o["autoDock"].toBool(true);
        p.peekOnHover=o["peekOnHover"].toBool(true);
        p.rememberDock=o["rememberDock"].toBool(true);
        QPoint edge(o["dockX"].toInt(),o["dockY"].toInt());
        if(p.autoDock && p.rememberDock && edge.manhattanLength()==1)p.dockEdge=edge;
        p.skin=o["skin"].toString();
        p.smartSelect=o["smartSelect"].toBool(true);
        p.magnifier=o["magnifier"].toBool(true);
        p.history=o["history"].toBool();
        p.pos=QPoint(o["x"].toInt(-32000),o["y"].toInt(-32000));
        return p;
    }
};

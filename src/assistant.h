#pragma once
#include "keys.h"
#include "pet.h"
#include "settings.h"
#include "floating.h"
#include "capture.h"
#include "hover_tip.h"
#include "output.h"
#include "login.h"
#include <QSystemTrayIcon>
#include <QMenu>

class Assistant:public QObject {
    QString config;
    std::function<bool()> isFullscreen;
    Profile prefs;
    LoginEntry login;
    Keys keys;
    QMenu trayMenu,scenes;
    QSystemTrayIcon tray;
    Launcher launcher;
    QTimer visibility;
    HoverTip hoverTip;
    QFrame notice;
    QTimer noticeTimeout;
    QLabel *savedFilename;
    QString savedDirectory;
    void showSaved(const QString &path);
    bool userHidden=false,shooting=false;
    QStringList reports;
    bool eventFilter(QObject *object,QEvent *event) override;
    QString commit(Profile value);
    void launch(Scene group);
    void refreshMenus();
    void updateVisibility();
    void alert(QString message);
    void pinImage(const QImage &image,QPoint position);
    bool saveImage(const QImage &image,bool ask=false);
    void finish(QString op,QImage image,QRect area);
    void showHistory();
public:
    History history;
    Pet pet;
    Capture overlay;
    LongPanel panel;
    Settings settings;
    explicit Assistant(QString folder,std::function<bool()> displayCheck={},QSettings *startup=nullptr);
    void start();
    void perform(QString id);
    void beginCapture(QImage image,QPoint origin);
};

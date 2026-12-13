#include "assistant.h"
#include "menu.h"
#include "pictures.h"
#include "general.h"
#include <QDialog>
#include <QListWidget>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QDateTime>
#include <dwmapi.h>

namespace {
bool fullscreen(){
    HWND w=GetForegroundWindow();
    if(!w || w==GetShellWindow() || w==GetDesktopWindow() || IsIconic(w))return false;
    DWORD pid=0;
    GetWindowThreadProcessId(w,&pid);
    if(pid==GetCurrentProcessId())return false;
    wchar_t name[128]={};
    GetClassNameW(w,name,128);
    if(QStringList{"Progman","WorkerW","Shell_TrayWnd"}.contains(QString::fromWCharArray(name)))return false;
    RECT bounds{};
    MONITORINFO info{};info.cbSize=sizeof(info);
    if(!GetWindowRect(w,&bounds)||!GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&info))return false;
    auto screen=info.rcMonitor;
    return bounds.left<=screen.left && bounds.top<=screen.top &&
           bounds.right>=screen.right && bounds.bottom>=screen.bottom;
}
}
Assistant::Assistant(QString folder,std::function<bool()> displayCheck,QSettings *startup)
    :config(folder+"/profile.json"),isFullscreen(displayCheck?std::move(displayCheck):[] {
        return QGuiApplication::platformName()=="windows" && fullscreen();
    }),prefs(Profile::load(config)),login(startup),history(folder+"/history"){
    QDir().mkpath(folder);
    auto dispatch=[this](QString id){perform(id);};
    pet.action=keys.invoke=dispatch;
    pet.moved=[this](QPoint pos){
        prefs.pos=pos;prefs.dockEdge=pet.dockEdge();
        if(!prefs.save(config))alert("无法保存桌宠位置");
    };
    settings.resetPet=[this]{
        pet.restorePosition({-32000,-32000},{});
        pet.moved(pet.pos());
        userHidden=false;updateVisibility();
    };
    settings.commit=[this](Profile value){return commit(value);};
    settings.run=[this](Scene s){launch(s);};
    settings.clearHistory=[this]{history.clear();alert(history.files().isEmpty()?"截图历史已清空":"部分历史文件无法删除");};
    overlay.onDone=panel.done=[this](QString op,QImage image,QRect area){finish(op,image,area);};
    tray.setIcon(QIcon(catPortrait()));
    qApp->installEventFilter(this);
    // These two menus survive between openings and may change monitors.
    for(auto *menu:{&trayMenu,&scenes})
        connect(menu,&QMenu::aboutToShow,this,[menu]{
            styleMenu(*menu,QGuiApplication::screenAt(QCursor::pos()));
        });
    tray.setToolTip("糯米  ·  单击显示桌宠，右键打开工具箱");
    connect(&tray,&QSystemTrayIcon::activated,this,[this](auto reason){
        if(reason==QSystemTrayIcon::Trigger)perform("show");
    });
    connect(&visibility,&QTimer::timeout,this,&Assistant::updateVisibility);
    notice.setObjectName("保存提示");
    notice.setWindowFlags(Qt::Tool|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint|Qt::WindowDoesNotAcceptFocus);
    notice.setAttribute(Qt::WA_ShowWithoutActivating);
    notice.setStyleSheet(R"(
        QFrame#保存提示{background:#fcfdfb;border:1px solid #bdd5ca;}
        QLabel{color:#41635a;font:14px 'Microsoft YaHei UI';}
        QPushButton{color:#12664e;background:#e6f4ee;padding:6px 12px;border-radius:6px;}
        QPushButton:hover{background:#ccecdf;}
    )");
    auto column=new QVBoxLayout(&notice);column->setContentsMargins(18,14,18,14);column->setSpacing(8);
    auto title=new QLabel("✓  截图已保存");title->setStyleSheet("font-size:16px;font-weight:bold;color:#17745e");
    column->addWidget(title);
    savedFilename=new QLabel;savedFilename->setTextFormat(Qt::PlainText);column->addWidget(savedFilename);
    auto open=new QPushButton("打开所在文件夹");open->setObjectName(open->text());open->setCursor(Qt::PointingHandCursor);
    column->addWidget(open,0,Qt::AlignRight);
    connect(open,&QPushButton::clicked,this,[this]{notice.hide();openLocalDirectory(savedDirectory);});
    noticeTimeout.setSingleShot(true);
    connect(&noticeTimeout,&QTimer::timeout,&notice,&QWidget::hide);
}
void Assistant::showSaved(const QString &path){
    auto *display=QGuiApplication::screenAt(QCursor::pos());
    if(!display)display=QGuiApplication::primaryScreen();
    const auto bounds=display->availableGeometry();
    const int width=qMin(360,bounds.width()-32);
    notice.setFixedWidth(width);
    savedDirectory=QFileInfo(path).absolutePath();
    savedFilename->setText(savedFilename->fontMetrics().elidedText(QFileInfo(path).fileName(),Qt::ElideMiddle,width-40));
    notice.adjustSize();
    notice.move(bounds.right()-width-15,bounds.bottom()-notice.height()-15);
    notice.show();noticeTimeout.start(2000);
}
bool Assistant::eventFilter(QObject *object,QEvent *event){
    if(event->type()==QEvent::Polish){
        if(auto *menu=qobject_cast<QMenu*>(object);menu && menu->styleSheet().isEmpty())
            styleMenu(*menu,QGuiApplication::screenAt(QCursor::pos()));
    }else if(event->type()==QEvent::Show){
        // The default popup placement can extend over the Windows taskbar.
        if(auto *menu=qobject_cast<QMenu*>(object)){
            const auto pos=keepVisible(menu->pos(),menu->size());
            if(pos!=menu->pos())menu->move(pos);
        }
    }
    return false;
}
void Assistant::start(){
    userHidden=prefs.general.hidden;
    const auto entry=login.current();
    const auto exe=login.executable(entry);
    prefs.general.login=!exe.isEmpty();
    pet.apply(prefs);
    pet.restorePosition(prefs.pos,prefs.dockEdge);
    refreshMenus();
    if(QGuiApplication::platformName()=="windows"){
        tray.setContextMenu(&trayMenu);tray.show();
        auto failed=keys.bind(prefs);
        if(!failed.isEmpty())alert(failed);
        visibility.start(700);
    }
    updateVisibility();
    if(!exe.isEmpty() && entry!=login.command() && !QCoreApplication::arguments().contains("--login")){
        auto text=QFileInfo::exists(exe)?"开机启动项指向另一份糯米。":"原开机启动路径已失效。";
        if(QMessageBox::question(nullptr,"更新糯米启动路径",QString(text)+"是否改为当前程序？\n"+
            QDir::toNativeSeparators(QCoreApplication::applicationFilePath()),QMessageBox::Yes|QMessageBox::No,
            QMessageBox::No)==QMessageBox::Yes){
            if(auto error=login.replace(entry,login.command());!error.isEmpty())
                QMessageBox::warning(nullptr,"更新失败",error);
        }
    }
}
void Assistant::updateVisibility(){
    bool shown=!userHidden && !shooting && !isFullscreen();
    if(!shown)pet.closeMenu();
    if(pet.isVisible()!=shown)pet.setVisible(shown);
}
void Assistant::refreshMenus(){
    trayMenu.clear();scenes.clear();
    auto item=[this](QString title,QString id){
        trayMenu.addAction(title,[this,id]{perform(id);});
    };
    item("显示桌宠","show");item("隐藏桌宠","hide");trayMenu.addSeparator();
    auto caption=[](QString name,const QString &key){
        name.replace("&","&&").replace('\t',' ');
        return key.isEmpty()?name:name+"\u2003\t"+key;
    };
    item(caption("截图",prefs.captureKey),"capture");
    item(caption("剪贴板贴图",prefs.pinKey),"pin");
    scenes.setTitle("启动场景");
    for(auto &scene:prefs.scenes){
        scenes.addAction(caption(scene.name,scene.key),[this,scene]{launch(scene);});
    }
    scenes.addSeparator();scenes.addAction("管理场景…",[this]{perform("settings");});
    trayMenu.addMenu(&scenes);item("最近截图","history");item("工具箱…","settings");
    trayMenu.addSeparator();trayMenu.addAction("退出糯米",qApp,&QApplication::quit);
}
QString Assistant::commit(Profile value){
    if(auto error=validate(value);!error.isEmpty())return error;
    if(value.general.directory!=prefs.general.directory || value.general.prefix!=prefs.general.prefix ||
       value.general.mode!=prefs.general.mode || value.general.dated!=prefs.general.dated){
        if(auto error=checkPictures(value.general);!error.isEmpty())return error;
    }
    if(QGuiApplication::platformName()=="windows"){
        auto error=keys.bind(value);
        if(!error.isEmpty()){keys.bind(prefs);return error;}
    }
    value.pos=prefs.pos;
    value.dockEdge=value.autoDock?pet.dockEdge():QPoint{};
    const bool changeLogin=value.general.login!=prefs.general.login;
    const auto previous=changeLogin?login.current():QString{};
    const auto desired=value.general.login?login.command():QString{};
    if(changeLogin){
        if(auto error=login.replace(previous,desired);!error.isEmpty()){
            if(QGuiApplication::platformName()=="windows")keys.bind(prefs);
            return error;
        }
    }
    if(!value.save(config)){
        if(QGuiApplication::platformName()=="windows")keys.bind(prefs);
        if(changeLogin && !login.replace(desired,previous).isEmpty())return "配置保存失败，启动项未能还原，请检查系统启动设置。";
        return "保存失败，请检查本地目录权限";
    }
    prefs=value;pet.apply(prefs);refreshMenus();pet.react("开心");return {};
}
void Assistant::alert(QString message){
    if(tray.isVisible())tray.showMessage("糯米",message,QSystemTrayIcon::Information,3500);
}
void Assistant::launch(Scene scene){
    if(scene.items.isEmpty()){alert("场景还没有软件，请先在工具箱添加");return;}
    if(launcher.active()){alert("上一组程序仍在启动");return;}
    reports.clear();pet.react("启动");
    launcher.start(scene,[this,scene](QString message){
        reports<<message;
        if(reports.size()==scene.items.size()){
            int failed=reports.filter("失败 ·").size(),skipped=reports.filter("跳过 ·").size();
            QString result=QString("%1  ·  启动 %2  /  跳过 %3  /  失败 %4").arg(scene.name)
                .arg(reports.size()-failed-skipped).arg(skipped).arg(failed);
            if(failed)result+="\n"+reports.filter("失败 ·").mid(0,3).join("\n");
            alert(result);pet.react("开心");
        }
    });
}
void Assistant::pinImage(const QImage &image,QPoint position){
    if(image.isNull()){alert("剪贴板里没有图片");return;}
    auto pin=new Pin(image);pin->setAttribute(Qt::WA_DeleteOnClose);
    pin->save=[this](const QImage &im,bool ask){saveImage(im,ask);};
    pin->move(keepVisible(position,pin->size()));pin->show();
}
void Assistant::showHistory(){
    if(!prefs.history){settings.openPage(prefs,2);return;}
    QDialog dialog;
    dialog.setWindowTitle("最近截图  ·  双击置顶");dialog.resize(600,410);
    QVBoxLayout l(&dialog);
    auto list=new QListWidget;
    list->setIconSize({144,80});list->setSpacing(6);l.addWidget(list);
    for(auto &file:history.files()){
        auto item=new QListWidgetItem(QIcon(file),QFileInfo(file).lastModified().toString("MM 月 dd 日   hh:mm:ss"),list);
        item->setData(Qt::UserRole,file);
    }
    if(!list->count())l.addWidget(new QLabel("还没有截图。完成截图后会显示在这里。"));
    connect(list,&QListWidget::itemDoubleClicked,&dialog,[&](QListWidgetItem *row){
        pinImage(QImage(row->data(Qt::UserRole).toString()),QCursor::pos());dialog.accept();
    });
    dialog.exec();
}
void Assistant::perform(QString id){
    if(shooting || QApplication::activeModalWidget())return;
    pet.closeMenu();
    if(id=="capture"){
        notice.hide();
        hoverTip.hide();
        shooting=true;
        updateVisibility();
        QTimer::singleShot(18,this,[this]{
            DwmFlush();
            auto area=desktopRect();
            beginCapture(grabPixels(area),area.topLeft());
        });
    } else if(id=="hide"||id=="show"){
        userHidden=id=="hide";
        if(!userHidden)pet.move(keepVisible(pet.pos(),pet.size()));
        updateVisibility();
    } else if(id=="settings"||id=="preferences"){
        if(settings.isVisible()){settings.showNormal();settings.raise();settings.activateWindow();}
        else settings.openPage(prefs,id=="settings"?0:2);
    } else if(id=="history")showHistory();
    else if(id=="pin")pinImage(QApplication::clipboard()->image(),QCursor::pos());
    else if(id=="scenes"){
        if(prefs.scenes.isEmpty())perform("settings");
        else scenes.popup(QCursor::pos());
    } else if(id=="manage")trayMenu.popup(QCursor::pos());
    else if(id.startsWith("scene:")){
        for(auto &s:prefs.scenes)if(s.name==id.mid(6)){launch(s);break;}
    }
}
void Assistant::beginCapture(QImage image,QPoint origin){
    notice.hide();
    shooting=true;updateVisibility();
    if(image.isNull()){alert("无法读取桌面");finish("cancel",{},{});return;}
    overlay.smartSelect=prefs.smartSelect;overlay.magnifier=prefs.magnifier;
    overlay.begin(std::move(image),origin);
}
bool Assistant::saveImage(const QImage &image,bool ask){
    const auto path=savePicture(image,prefs.general,ask);
    if(path.isEmpty())return false;
    if(prefs.general.notify)showSaved(path);
    if(prefs.general.openFolder)openLocalDirectory(QFileInfo(path).absolutePath());
    return true;
}
void Assistant::finish(QString op,QImage image,QRect area){
    if(op=="long"){
        if(area.height()<60){alert("长截图请选取至少 60 像素高的区域");}
        else{panel.start(image,area);return;}
    }
    bool completed=false;
    if(op=="copy"){copyPrivate(image);completed=true;}
    if(op=="pin"){pinImage(image,area.topLeft());completed=true;}
    if(op=="save")completed=saveImage(image);
    else if(completed && prefs.general.mode==General::Automatic)saveImage(image);
    if(completed){
        if(prefs.general.sound)QApplication::beep();
        if(prefs.history && !history.record(image,true))alert("无法保存本机历史");
        pet.react("拍照");
    }
    shooting=false;
    updateVisibility();
}

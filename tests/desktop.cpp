#include "assistant.h"
#include <QTest>
#include <QTemporaryDir>
#include <QStyleHints>
#include <QStyle>
#include <QElapsedTimer>
#include <QFile>
#include <QTextStream>
#include <QScreen>
#include <psapi.h>
#include <dwmapi.h>

#define REQUIRE(x) if(!(x)){ out<<"FAIL line "<<__LINE__<<": "<<#x<<Qt::endl;return 1; }
static double cpu(){
    FILETIME c,e,k,u;
    GetProcessTimes(GetCurrentProcess(),&c,&e,&k,&u);
    auto t=[](FILETIME f){return (double(f.dwHighDateTime)*4294967296.+f.dwLowDateTime)/10000.;};
    return t(k)+t(u);
}
int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    app.setQuitOnLastWindowClosed(false);
    QTemporaryDir temp;
    QFile report("desktop-check.txt");if(!report.open(QIODevice::WriteOnly))return 2;
    QTextStream out(&report);
    REQUIRE(temp.isValid())
    Profile p;p.captureKey="Ctrl+Alt+Shift+F9";p.pinKey="";
    REQUIRE(p.save(temp.filePath("profile.json")))
    Assistant a(temp.path(),[]{return false;});a.start();
    QTest::qWait(220);
    out<<"display_policy=visible fixture (fullscreen detection tested separately)"<<Qt::endl;
    REQUIRE(a.pet.isVisible())
    out<<"desktop="<<desktopRect().width()<<"x"<<desktopRect().height()<<" screens="<<app.screens().size()<<Qt::endl;
    REQUIRE(QGuiApplication::primaryScreen()->devicePixelRatio()==1.)
    auto folder=QDir::currentPath()+"/";
    QElapsedTimer watch;
    for(int i=0;i<5;++i){
        watch.restart();QTest::mouseClick(&a.pet,Qt::LeftButton);
        QCoreApplication::processEvents();
        REQUIRE(a.pet.menuVisible())
        auto ring=a.pet.ringButton("capture")->window();
        ring->repaint();DwmFlush();
        REQUIRE(a.pet.ringButton("scenes")->text()=="启动场景")
        REQUIRE(a.pet.ringButton("settings")->text()=="工具箱")
        out<<"menu_ms="<<watch.elapsed()<<Qt::endl;
        if(!i)ring->grab().save(folder+"menu.png");
        a.pet.closeMenu();QTest::qWait(85);
    }
    for(int i=0;i<5;++i){
        watch.restart();
        REQUIRE(PostThreadMessageW(GetCurrentThreadId(),WM_HOTKEY,201,MAKELPARAM(MOD_CONTROL|MOD_ALT|MOD_SHIFT,VK_F9)))
        while(!a.overlay.isVisible()&&watch.elapsed()<1500)QTest::qWait(2);
        REQUIRE(a.overlay.isVisible() && !a.pet.isVisible())
        a.overlay.repaint();DwmFlush();
        out<<"capture_ms="<<watch.elapsed()<<Qt::endl;
        REQUIRE(a.overlay.geometry()==desktopRect())
        QTest::keyClick(&a.overlay,Qt::Key_Escape);QTest::qWait(85);
        REQUIRE(!a.overlay.isVisible() && a.pet.isVisible())
    }
    REQUIRE(a.history.files().isEmpty())
    auto sample=p;
    sample.scenes.append(Scene{"开发","Ctrl+Alt+8",{{"C:/Apps/Editor.exe","",0,true},{"D:/Workspace","",500,false}}});
    for(int i=0;i<3;i++){
        a.settings.openPage(sample,i);QTest::qWait(110);
        a.settings.grab().save(folder+QString("settings%1.png").arg(i));
    }
    auto image=a.settings.grab().toImage();
    a.settings.hide();
    a.overlay.begin(image,{0,0});
    QTest::mousePress(&a.overlay,Qt::LeftButton,{},QPoint(170,60));
    QTest::mouseRelease(&a.overlay,Qt::LeftButton,{},QPoint(890,370));
    QTest::qWait(80);a.overlay.grab().save(folder+"capture.png");
    QTest::keyClick(&a.overlay,Qt::Key_Escape);
    QTest::qWait(400);
    QEventLoop idleLoop;
    QTimer::singleShot(12000,&idleLoop,&QEventLoop::quit);
    double start=cpu();watch.restart();idleLoop.exec();
    double oneCore=100.*(cpu()-start)/watch.elapsed();
    out<<"cpu_one_core_pct="<<oneCore<<Qt::endl;
    out<<"cpu_system_pct="<<oneCore/GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)<<Qt::endl;
    PROCESS_MEMORY_COUNTERS mem{};
    GetProcessMemoryInfo(GetCurrentProcess(),&mem,sizeof(mem));
    out<<"working_set_MiB="<<mem.WorkingSetSize/1048576.<<Qt::endl;
    REQUIRE(oneCore<=1.0)
    REQUIRE(mem.WorkingSetSize<150*1048576)
    out<<"PASS"<<Qt::endl;
}

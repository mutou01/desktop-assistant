#include "assistant.h"
#include <QScreen>
#include <QTemporaryDir>
#include <QTest>
#include <QPushButton>
#include <QCheckBox>
#include <QPainter>
#include <windows.h>
#include <dwmapi.h>


#define CHECK(x) do{if(!(x)){qCritical()<<"FAIL"<<__LINE__<<#x;return 1;}}while(false)

static void mouse(Pet &pet,QEvent::Type type,QPoint point){
    QMouseEvent event(type,pet.mapFromGlobal(point),point,
                      type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
                      type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,{});
    QApplication::sendEvent(&pet,&event);
}
static void drag(Pet &pet,QPoint start,QPoint end){
    mouse(pet,QEvent::MouseButtonPress,start);
    mouse(pet,QEvent::MouseMove,end);
    mouse(pet,QEvent::MouseButtonRelease,end);
}
static QRect ink(Pet &pet){
    auto image=pet.grab().toImage();
    QRect visible;
    for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x)
        if(image.pixelColor(x,y).alpha()>100)visible|=QRect(x,y,1,1);
    return visible;
}

// Capture only the actual transparent widget, never the user's desktop.
static int demo(QDir out){
    Pet pet;
    pet.setFixedSize(196,196);
    Profile p;p.energy=0;pet.apply(p);
    pet.move(176,250);pet.show();
    QCursor::setPos(540,420);
    QTest::qWait(200);
    QElapsedTimer clock;clock.start();
    QList<QImage> frames;
    for(int i=0;i<116;++i){
        if(i==2)mouse(pet,QEvent::MouseButtonPress,pet.geometry().center());
        if(i>=3 && i<=10)mouse(pet,QEvent::MouseMove,{273-(i-2)*22,347});
        if(i==10)mouse(pet,QEvent::MouseButtonRelease,{97,347});
        if(i==34)QCursor::setPos(10,320);
        if(i==64)QCursor::setPos(540,420);
        if(i==93)mouse(pet,QEvent::MouseButtonPress,{8,300});
        if(i>93 && i<=103)mouse(pet,QEvent::MouseMove,{8+((i-93)*176/10),300});
        if(i==103)mouse(pet,QEvent::MouseButtonRelease,{184,300});
        QTest::qWait(qMax(1,40*(i+1)-int(clock.elapsed())));
        QImage frame(428,248,QImage::Format_RGB32);frame.fill(QColor("#fcfdfb"));
        QPainter painter(&frame);
        painter.drawPixmap(pet.pos()-QPoint(0,224),pet.grab());
        painter.end();frames<<frame;
        if(i>=10 && i<20){
            const auto bounds=ink(pet);
            CHECK(bounds.top()>0 && bounds.bottom()<pet.height()-1);
        }
        if(i==25 || i==53 || i==89 || i==105)qInfo()<<"frame"<<i<<ink(pet);
        if(i==25 || i==89)CHECK(ink(pet).width()<45);
        if(i==53)CHECK(ink(pet).width()>90 && ink(pet).width()<140);
        if(i==105)CHECK(pet.mask().isEmpty());
    }
    for(int i=0;i<frames.size();++i)CHECK(frames[i].save(out.filePath(QString("frame-%1.png").arg(i,3,10,QChar('0')))));
    return 0;
}

static int desktop(QDir out){
    const auto work=qApp->primaryScreen()->availableGeometry();
    QWidget board(nullptr,Qt::Tool|Qt::WindowStaysOnTopHint|Qt::FramelessWindowHint);
    auto anchor=work.topLeft()+QPoint(0,work.height()/3);
    board.setGeometry(QRect(anchor,QSize(440,280)));
    board.setStyleSheet("background:#fcfdfb");board.show();board.raise();
    Pet pet;
    Profile p;p.ring={"pin","history","settings","scenes"};p.energy=0;
    pet.apply(p);pet.move(anchor+QPoint(220,36));pet.show();pet.raise();
    QTest::qWait(150);
    const auto boardId=reinterpret_cast<HWND>(board.winId());
    const auto petId=reinterpret_cast<HWND>(pet.winId());
    auto at=[](QPoint pt){return WindowFromPoint({pt.x(),pt.y()});};
    auto start=pet.geometry().center();
    auto dest=start-QPoint(210,0);
    CHECK(at(start)==petId);
    drag(pet,start,dest);
    QTest::qWait(400);DwmFlush();
    CHECK(!pet.mask().isEmpty());
    CHECK(at(pet.geometry().center())==boardId);
    auto ear=pet.pos()+QPoint(5,pet.height()/4);
    CHECK(at(ear)==petId);
    auto pixels=grabPixels(board.geometry());
    CHECK(pixels.pixelColor(board.mapFromGlobal(start))==QColor("#fcfdfb"));
    CHECK(pixels.save(out.filePath("windows-rest.png")));
    QTest::mouseClick(&pet,Qt::LeftButton,{},pet.mapFromGlobal(ear));
    QTest::qWait(120);
    CHECK(pet.menuVisible());
    auto ring=pet.ringButton("pin")->window();
    CHECK(work.contains(ring->geometry()) && ring->grab().save(out.filePath("menu.png")));
    pet.closeMenu();
    drag(pet,ear,ear+QPoint(180,0));QTest::qWait(100);DwmFlush();
    CHECK(pet.mask().isEmpty() && at(pet.geometry().center())==petId);
    CHECK(at(ear)==boardId);
    CHECK(grabPixels(board.geometry()).save(out.filePath("windows-free.png")));
    return 0;
}

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    QDir out(app.arguments().value(1,"edge-frames"));
    CHECK(out.mkpath("."));
    if(app.platformName()=="windows")return desktop(out);
    CHECK(app.platformName()=="offscreen");
    if(app.arguments().contains("--demo"))return demo(out);
    const QRect work=app.primaryScreen()->availableGeometry();
    const QPoint mid=work.center();
    const QRect monitor(0,0,1920,1080),usable(0,0,1920,1020);
    const QList<QRect> displays{monitor,{-1280,0,1280,720},{1920,0,1440,1080}};
    CHECK(dockingSide({0,320,124,124},usable,monitor,displays).isNull());
    CHECK(dockingSide({1796,320,124,124},usable,monitor,displays).isNull());
    CHECK(dockingSide({0,800,124,124},usable,monitor,displays)==QPoint(-1,0));
    CHECK(dockingSide({300,872,124,124},usable,monitor,displays)==QPoint(0,1));
    CHECK(dockingSide({300,871,124,124},usable,monitor,displays).isNull());
    CHECK(dockingSide({0,12,124,124},usable,monitor,displays)==QPoint(0,-1));
    CHECK(dockingSide({0,12,124,124},usable,monitor,{monitor})==QPoint(-1,0));
    QCursor::setPos(mid);
    Pet pet;Profile profile;profile.energy=0;pet.apply(profile);
    pet.move(mid-pet.rect().center());pet.show();
    QTest::qWait(60);
    const int size=pet.width();
    const auto full=ink(pet);
    CHECK(full.width()>0.8*size);
    int index=0;
    for(QPoint outward:{QPoint(-1,0),QPoint(1,0),QPoint(0,-1),QPoint(0,1)}){
        const auto span=[&](QRect r){return outward.x()?r.width():r.height();};
        auto depth=[&]{return span(ink(pet));};
        auto edge=mid+outward*(span(work)/2-1);
        auto drop=edge-outward*(size/2+18);
        drag(pet,pet.geometry().center(),drop);
        CHECK(QTest::qWaitFor([&]{return depth()<span(full)-10 && depth()>size*.3;},280));
        auto moving=depth();
        QTest::qWait(330);
        qInfo()<<"edge"<<outward<<pet.geometry()<<"depth"<<moving<<depth();
        CHECK(depth()>=size*.09 && depth()<=size*.24 && moving>depth());
        CHECK(!pet.mask().contains(pet.rect().center()) && work.contains(pet.geometry()));
        CHECK(pet.grab().save(out.filePath(QString("rest-%1.png").arg(index))));
        QCursor::setPos(edge-outward*4);
        CHECK(QTest::qWaitFor([&]{return depth()>.45*size;},650));
        QTest::qWait(260);
        CHECK(depth()>.48*size && depth()<.72*size);
        CHECK(pet.grab().save(out.filePath(QString("peek-%1.png").arg(index++))));
        QCursor::setPos(mid);QTest::qWait(400);
        CHECK(depth()>.48*size);
        QTest::qWait(650);
        CHECK(depth()<.24*size);
        auto start=edge-outward*8;
        drag(pet,start,start-outward*145);
        CHECK(!pet.menuVisible() && pet.mask().isEmpty() && depth()>.78*size);
        CHECK(work.contains(pet.geometry()));
        pet.move(mid-pet.rect().center());
    }
    pet.hide();
    pet.show();
    QString action;
    pet.action=[&](QString id){action=id;};
    pet.restorePosition({0,mid.y()-size/2},{-1,0});
    QTest::mouseClick(&pet,Qt::RightButton,{},QPoint(5,size/4));
    CHECK(action=="manage");
    QTest::mouseDClick(&pet,Qt::LeftButton,{},QPoint(5,size/4));
    CHECK(action=="capture" && !pet.menuVisible());
    pet.hide();
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const auto file=tmp.filePath("profile.json");
    const auto left=QPoint(work.left()+size/2,mid.y());
    QImage custom(200,60,QImage::Format_ARGB32);custom.fill(Qt::transparent);
    {QPainter paint(&custom);paint.fillRect(QRect(40,5,120,50),Qt::red);}
    profile.skin=tmp.filePath("skin.png");CHECK(custom.save(profile.skin));
    pet.apply(profile);pet.show();
    pet.restorePosition({mid.x(),work.bottom()-size+1},{0,1});
    CHECK(ink(pet).height()>=9 && ink(pet).height()<20);
    pet.restorePosition({100000,100000},{0,1});
    CHECK(pet.mask().isEmpty() && work.contains(pet.geometry()));
    pet.hide();
    {
        Assistant a(tmp.path(),[]{return false;});a.start();
        a.settings.openPage(Profile::load(file),1);
        auto check=[&](QString name){return a.settings.findChild<QCheckBox*>(name);};
        for(auto name:{"自动贴边收起","鼠标靠近时探头","记住上次贴边位置"})
            CHECK(check(name) && check(name)->isChecked());
        drag(a.pet,a.pet.geometry().center(),left);
        check("鼠标靠近时探头")->click();
        a.settings.findChild<QPushButton*>("保存设置")->click();
        CHECK(!a.settings.isVisible());
    }
    {
        bool fullscreen=false;
        Assistant a(tmp.path(),[&]{return fullscreen;});a.start();
        auto &cat=a.pet;
        CHECK(cat.geometry().left()==work.left() && ink(cat).width()<=size*.24);
        QCursor::setPos(work.left()+3,mid.y());QTest::qWait(500);
        CHECK(ink(cat).width()<=size*.24);
        QTest::mouseClick(&cat,Qt::LeftButton,{},QPoint(3,size/2));
        CHECK(cat.menuVisible() && work.contains(cat.ringButton("capture")->window()->geometry()));
        cat.closeMenu();QTest::qWait(400);
        CHECK(ink(cat).width()<=size*.24);
        a.perform("hide");CHECK(!cat.isVisible());
        a.perform("show");CHECK(cat.isVisible() && ink(cat).width()<=size*.24);
        fullscreen=true;a.perform("show");CHECK(!cat.isVisible());
        fullscreen=false;a.perform("show");
        QImage sample(600,400,QImage::Format_RGB32);sample.fill(Qt::white);
        a.beginCapture(sample,{});CHECK(!cat.isVisible());
        QTest::keyClick(&a.overlay,Qt::Key_Escape);
        CHECK(cat.isVisible() && ink(cat).width()<=size*.24);
        a.settings.openPage(Profile::load(file),1);
        auto reset=a.settings.findChild<QPushButton*>("恢复桌宠位置");
        CHECK(reset);reset->click();
        CHECK(cat.mask().isEmpty() && work.contains(cat.geometry()) && cat.x()>work.left()+24);
        auto automatic=a.settings.findChild<QCheckBox*>("自动贴边收起");
        auto remember=a.settings.findChild<QCheckBox*>("记住上次贴边位置");
        remember->click();automatic->click();CHECK(!remember->isEnabled());
        CHECK(a.settings.commit(a.settings.value()).isEmpty());
        drag(cat,cat.geometry().center(),left);
        QTest::qWait(420);CHECK(ink(cat).width()>.8*size);
        automatic->click();CHECK(a.settings.commit(a.settings.value()).isEmpty());
        drag(cat,cat.geometry().center(),mid);
        drag(cat,mid,left);QTest::qWait(400);
        CHECK(ink(cat).width()<=size*.24);
    }
    Assistant fresh(tmp.path(),[]{return false;});fresh.start();
    CHECK(fresh.pet.mask().isEmpty() && ink(fresh.pet).width()>.8*size);
    return 0;
}

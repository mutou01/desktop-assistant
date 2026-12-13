#include "assistant.h"
#include "floating.h"
#include "keys.h"
#include "settings.h"
#include "pet.h"
#include "capture.h"
#include "output.h"
#include "stitch.h"
#include "editor.h"
#include "launcher.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QTest>
#include <QPushButton>
#include <QToolButton>
#include <QSpinBox>
#include "profile.h"
#define CHECK(x) do { if(!(x)){qCritical()<<"FAIL"<<__LINE__<<#x; return 1;} } while(false)

int main(int argc, char **argv) {
    QApplication app(argc,argv);
    if(argc==3 && QString(argv[1])=="--probe"){
        QFile marker(QCoreApplication::arguments().last());
        return marker.open(QIODevice::WriteOnly) && marker.write("ok")==2 ? 0:1;
    }
    app.setStyle("Fusion");
    app.setFont(QFont("Microsoft YaHei UI",10));
    QTemporaryDir dir;
    CHECK(dir.isValid());
    auto file=dir.filePath("偏好.json");
    Profile p = Profile::load(file);
    CHECK(!p.history && p.scenes.isEmpty());
    p.scenes.append({"专注","Ctrl+Alt+7",{{"C:/工具 A/test.exe","--file \"空 格\"",320,true}}});
    p.ring={"settings","capture"};
    p.doubleClick="scene:专注";
    CHECK(p.save(file));
    auto restored=Profile::load(file);
    CHECK(restored.scenes.size()==1 && restored.scenes.front().items.size()==1);
    CHECK(restored.scenes.front().items[0].args=="--file \"空 格\"");
    CHECK(restored.scenes[0].items[0].delay==320 && restored.scenes[0].key=="Ctrl+Alt+7");
    CHECK(restored.ring==p.ring && restored.doubleClick==p.doubleClick);
    auto exe=app.applicationFilePath();
    QStringList events;
    QString mark=dir.filePath("真实 启动.ok");
    Scene batch{"验证","",{{exe,"",0,true},{"Z:/不存在.exe","",0,false},
        {exe,"--probe \""+mark+"\"",180,false}}};
    Launcher runner;
    QElapsedTimer timer;timer.start();
    runner.start(batch,[&](QString s){events<<s;});
    for(int i=0;i<200 && !QFile::exists(mark);i++) QTest::qWait(20);
    CHECK(QFile::exists(mark) && timer.elapsed()>=160 && events.size()==3);
    CHECK(events[0].contains("跳过") && events[1].contains("失败") && events[2].contains("已启动"));
    // A second binary name distinguishes two targets, even for one-shot programs.
    QString second=dir.filePath("第二个 测试程序.exe");
    CHECK(QFile::copy(exe,second));
    // The second test binary lives outside the portable folder. Inherit only its test runtime.
    qputenv("PATH",QDir::toNativeSeparators(app.applicationDirPath()).toLocal8Bit()+";"+qgetenv("PATH"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH",QDir(app.applicationDirPath()).filePath("platforms").toLocal8Bit());
    qputenv("QT_QPA_PLATFORM","offscreen");
    QString firstMarker=dir.filePath("A.ok"),secondMarker=dir.filePath("B.ok");
    auto probe=[&](QString path,QString result){
        return Task{path,"--probe \""+result+"\"",60,false};
    };
    Scene pair{"批量","",{probe(exe,firstMarker),probe(second,secondMarker)}};
    events.clear();
    CHECK(runner.start(pair,[&](QString s){events<<s;}));
    CHECK(!runner.start(pair,[](QString){}));
    for(int i=0;i<200 && (!QFile::exists(firstMarker)||!QFile::exists(secondMarker));++i)
        QTest::qWait(20);
    CHECK(QFile::exists(firstMarker) && QFile::exists(secondMarker));
    CHECK(events.size()==2 && events[1].startsWith("第二个 测试程序.exe"));
    QTest::qWait(100);
    CHECK(!localPath("//server/doc/a.exe") && !localPath("https://example.org"));
    QImage page(420,960,QImage::Format_RGB32);
    QRandomGenerator random(771);
    for(int y=0;y<960;y++) for(int x=0;x<420;x++) page.setPixel(x,y,random.generate()|0xff000000);
    Editor ed(page);
    Visnip::AnnotationItem box;
    box.rect=QRectF(4,4,80,42);
    ed.add(box);
    CHECK(ed.result()!=page && ed.undo() && ed.result()==page);
    CHECK(ed.redo() && ed.result()!=page);
    box.type=Visnip::AnnotationType::Mosaic;
    ed.add(box);
    CHECK(ed.result().pixel(30,30)!=page.pixel(30,30));
    CHECK(ed.result().pixel(120,120)==page.pixel(120,120));
    ScrollPage scroll(page.copy(0,0,420,500));
    CHECK(!scroll.append(page.copy(0,0,420,500)));
    CHECK(scroll.append(page.copy(0,215,420,500)));
    CHECK(!scroll.append(page.copy(0,100,420,500)));
    CHECK(scroll.append(page.copy(0,460,420,500)));
    CHECK(scroll.image()==page);
    QImage unrelated(420,500,QImage::Format_RGB32);
    unrelated.fill(Qt::white);
    CHECK(!scroll.append(unrelated) && scroll.image()==page);
    History history(dir.filePath("history"));
    CHECK(!history.record(page,false) && history.files().isEmpty());
    CHECK(history.record(page,true) && history.files().size()==1);
    CHECK(QImage(history.files().first())==page);
    copyPrivate(page);
    CHECK(QApplication::clipboard()->image()==page);
    CHECK(QApplication::clipboard()->mimeData()->hasFormat(
        "application/x-qt-windows-mime;value=\"ExcludeClipboardContentFromMonitorProcessing\""));
    history.clear();
    CHECK(history.files().isEmpty());
    Capture overlay;
    QImage output;
    overlay.onDone=[&](QString op,QImage result,QRect){if(op=="copy") output=result;};
    overlay.begin(page,{0,0});
    QTest::mousePress(&overlay,Qt::LeftButton,{},QPoint(30,50));
    QTest::mouseRelease(&overlay,Qt::LeftButton,{},QPoint(229,189));
    auto rect=overlay.findChild<QToolButton*>("矩形");
    CHECK(rect && rect->isVisible());
    rect->click();
    QTest::mousePress(&overlay,Qt::LeftButton,{},QPoint(46,63));
    QTest::mouseRelease(&overlay,Qt::LeftButton,{},QPoint(140,120));
    QTest::keyClick(&overlay,Qt::Key_Return);
    CHECK(output.size()==QSize(200,140) && output!=page.copy(30,50,200,140));
    CHECK(output.pixel(177,105)==page.pixel(207,155) && !overlay.isVisible());
    // An L-shaped mosaic should not fill the rectangle between its endpoints.
    const QRect area(30,40,340,260);
    const auto original=page.copy(area);
    overlay.begin(page,{0,0},area);
    auto *brush=overlay.findChild<QToolButton*>("马赛克");
    CHECK(brush && brush->isVisible());
    brush->click();
    auto at=[&](int x,int y){return area.topLeft()+QPoint(x,y);};
    QTest::mousePress(&overlay,Qt::LeftButton,{},at(45,45));
    auto moveBrush=[&](QPoint pos){
        QMouseEvent move(QEvent::MouseMove,pos,overlay.mapToGlobal(pos),Qt::NoButton,Qt::LeftButton,{});
        QApplication::sendEvent(&overlay,&move);
    };
    moveBrush(at(250,45));
    moveBrush(at(250,200));
    auto frame=[&]{return overlay.grab(area).toImage().convertToFormat(QImage::Format_RGB32);};
    const auto preview=frame();
    CHECK(preview.pixel(130,120)==original.pixel(130,120));
    CHECK(preview.pixel(130,45)!=original.pixel(130,45));
    CHECK(preview.pixel(250,45)!=original.pixel(250,45));
    QTest::mouseRelease(&overlay,Qt::LeftButton,{},at(250,200));
    CHECK(frame()==preview);
    QTest::keyClick(&overlay,Qt::Key_Z,Qt::ControlModifier);
    CHECK(frame().copy(20,20,280,205)==original.copy(20,20,280,205));
    QTest::keyClick(&overlay,Qt::Key_Y,Qt::ControlModifier);
    CHECK(frame()==preview);
    QTest::keyClick(&overlay,Qt::Key_Return);
    CHECK(output.size()==area.size() && output.pixel(130,120)==original.pixel(130,120));
    CHECK(output.pixel(130,45)==output.pixel(131,45) && output.pixel(250,150)!=original.pixel(250,150));
    Pet pet;
    QString chosen;
    pet.action=[&](QString id){chosen=id;};
    pet.apply(restored);
    pet.show();
    QTest::mouseClick(&pet,Qt::LeftButton);
    CHECK(pet.menuVisible());
    // The popup draws its own mascot. Moving the ring away from the edge must not leave two cats.
    CHECK(pet.grab().toImage().pixelColor(pet.rect().center()).alpha()==0);
    auto *cap=pet.ringButton("capture");
    CHECK(cap && !pet.ringButton("pin"));
    cap->click();
    CHECK(!pet.menuVisible() && chosen=="capture");
    CHECK(pet.grab().toImage().pixelColor(pet.rect().center()).alpha()>0);
    QTest::mouseDClick(&pet,Qt::LeftButton);
    CHECK(chosen=="scene:专注" && !pet.menuVisible());
    pet.hide();
    Settings settings;
    settings.openPage(p,0);
    auto add=settings.findChild<QPushButton*>("新建场景");
    CHECK(add);add->click();
    auto name=settings.findChild<QLineEdit*>("场景名称");
    CHECK(name);name->setText("工作");
    settings.addTask({exe,"--probe",50,true});
    CHECK(settings.value().scenes.size()==2);
    CHECK(settings.value().scenes.last().items.first().path==exe);
    CHECK(settings.value().scenes.last().name=="工作");
    for(auto *field:settings.findChildren<QLineEdit*>())
        CHECK(field->placeholderText()!="Press shortcut");
    settings.close();
    Profile invalid=restored;
    invalid.scenes[0].key=invalid.captureKey;
    CHECK(validate(invalid).contains("重复"));
    invalid.scenes[0].key="F12";
    CHECK(!validate(invalid).isEmpty());
    invalid.scenes[0].key="Ctrl+Shift+8";
    CHECK(validate(invalid).isEmpty());
    invalid.scenes[0].items[0].path="//server/share/file.exe";
    CHECK(!validate(invalid).isEmpty());
    Pin pin(page);
    pin.show();
    CHECK(pin.windowFlags().testFlag(Qt::WindowStaysOnTopHint));
    QTest::keyClick(&pin,Qt::Key_Escape);
    CHECK(!pin.isVisible());
    LongPanel panel;
    panel.start(page.copy(0,0,420,500),{0,0,420,500});
    panel.frame(page.copy(0,215,420,500));
    QImage tall;
    panel.done=[&](QString action,QImage data,QRect){if(action=="pin")tall=data;};
    panel.findChild<QPushButton*>("贴图")->click();
    CHECK(tall==page.copy(0,0,420,715) && !panel.isVisible());
    Assistant assistant(dir.filePath("local"));
    assistant.start();
    CHECK(assistant.pet.isVisible());
    bool game=true;
    Assistant fullscreenTest(dir.filePath("game"),[&]{return game;});
    fullscreenTest.start();
    CHECK(!fullscreenTest.pet.isVisible());
    game=false;
    fullscreenTest.perform("show");
    CHECK(fullscreenTest.pet.isVisible());
    fullscreenTest.perform("hide");
    assistant.perform("settings");
    CHECK(assistant.settings.isVisible());
    assistant.settings.hide();
    assistant.perform("hide");
    CHECK(!assistant.pet.isVisible());
    assistant.perform("show");
    CHECK(assistant.pet.isVisible());
    assistant.beginCapture(page,{0,0});
    CHECK(assistant.overlay.isVisible() && !assistant.pet.isVisible());
    QTest::keyClick(&assistant.overlay,Qt::Key_Escape);
    CHECK(!assistant.overlay.isVisible() && assistant.pet.isVisible());
    CHECK(assistant.history.files().isEmpty());
    assistant.beginCapture(page,{0,0});
    assistant.overlay.close();
    CHECK(assistant.pet.isVisible());
    overlay.begin(page,{0,0});
    auto drag=[&](QPoint a,QPoint b){
        QTest::mousePress(&overlay,Qt::LeftButton,{},a);
        QTest::mouseRelease(&overlay,Qt::LeftButton,{},b);
    };
    drag({30,50},{229,189});
    drag({90,90},{99,101});
    drag({238,200},{254,210});
    QTest::keyClick(&overlay,Qt::Key_Return);
    CHECK(output==page.copy(39,61,216,150));
    QImage another(25,25,QImage::Format_RGB32);
    for(int i=0;i<22;i++){
        another.fill(QColor(i,0,0));CHECK(history.record(another,true));
    }
    CHECK(history.files().size()==20);
    history.clear();
    if(argc>1 && QString(argv[1])=="--preview"){
        auto dest=QCoreApplication::arguments().last()+"/";
        CHECK(catPortrait(128).save(dest+"cat.ico","ICO"));
        CHECK(catPortrait(256).save(dest+"cat.png"));
        assistant.pet.toggleMenu();
        QTest::qWait(50);
        CHECK(assistant.pet.ringButton("capture")->window()->grab().save(dest+"menu.png"));
        assistant.pet.closeMenu();
        for(int i=0;i<3;i++){
            auto demo=p;demo.scenes[0].items={{"C:/Apps/Editor.exe","",0,true},{"D:/Workspace","",500,false}};
            settings.openPage(demo,i);QTest::qWait(20);
            CHECK(settings.grab().save(dest+QString("settings%1.png").arg(i)));
        }
        QImage sheet=settings.grab().toImage();
        overlay.begin(sheet,{0,0});
        QTest::mousePress(&overlay,Qt::LeftButton,{},QPoint(150,90));
        QTest::mouseRelease(&overlay,Qt::LeftButton,{},QPoint(800,385));
        QTest::qWait(50);
        CHECK(overlay.grab().save(dest+"capture.png"));
    }
    qInfo()<<"PASS";
    return 0;
}

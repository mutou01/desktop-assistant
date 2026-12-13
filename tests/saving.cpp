#include "assistant.h"
#include <QFileDialog>
#include <QImageReader>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>

#define CHECK(x) do{if(!(x)){qCritical()<<"FAIL"<<__LINE__<<#x;return 1;}}while(false)

int main(int argc,char **argv){
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    CHECK(app.platformName()=="offscreen");
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    Assistant a(tmp.path(),[]{return false;});
    Profile p;p.captureKey.clear();p.pinKey.clear();
    auto &g=p.general;g.mode=General::Automatic;
    g.directory=tmp.filePath("测试 目录");g.notify=false;
    CHECK(a.settings.commit(p).isEmpty());
    QDir dir(g.directory);
    QImage sample(220,90,QImage::Format_RGB32);sample.fill(QColor("#6fb58a"));
    auto files=[&]{return dir.entryList(QDir::Files);};
    a.overlay.onDone("copy",sample,sample.rect());
    CHECK(files().size()==1 && files()[0].startsWith("mochi-") && files()[0].endsWith(".png"));
    CHECK(QImage(dir.filePath(files()[0]))==sample && app.clipboard()->image()==sample);
    a.overlay.onDone("cancel",{},{});
    a.perform("pin");CHECK(files().size()==1);
    a.panel.done("pin",sample,sample.rect());CHECK(files().size()==2);
    a.overlay.onDone("save",sample,sample.rect());CHECK(files().size()==3);
    CHECK(a.history.files().isEmpty());
    g.mode=General::Direct;g.format="JPG";g.quality=70;g.dated=true;g.prefix="截图";
    CHECK(a.settings.commit(p).isEmpty());
    a.overlay.onDone("copy",sample,sample.rect());CHECK(files().size()==3);
    a.panel.done("save",sample,sample.rect());
    QDir day(dir.filePath(QDate::currentDate().toString("yyyy-MM-dd")));
    auto jpg=day.entryList({"*.jpg"},QDir::Files);
    CHECK(jpg.size()==1 && jpg.first().startsWith("截图-") && QImageReader(day.filePath(jpg.first())).format()=="jpeg");
    g.format="BMP";CHECK(a.settings.commit(p).isEmpty());
    QWidget *pin=nullptr;
    for(auto w:app.topLevelWidgets())if(w->windowTitle()=="糯米贴图")pin=w;
    CHECK(pin);
    QTest::keyClick(pin,Qt::Key_S,Qt::ControlModifier);
    auto bmp=day.entryList({"*.bmp"},QDir::Files);
    CHECK(bmp.size()==1 && QImageReader(day.filePath(bmp.first())).format()=="bmp");
    g.mode=General::Ask;g.dated=false;g.format="PNG";
    CHECK(a.settings.commit(p).isEmpty());
    bool asked=false;
    QTimer::singleShot(20,[&]{
        if(auto dialog=qobject_cast<QFileDialog*>(app.activeModalWidget())){
            asked=dialog->directory()==dir;
            dialog->reject();
        }
    });
    a.overlay.onDone("save",sample,sample.rect());CHECK(asked && files().size()==3);
    // A manual choice can differ from the configured directory.
    const auto synced=tmp.filePath("OneDrive");
    CHECK(QDir().mkpath(synced));
    bool warned=false;
    QTimer::singleShot(50,[&]{
        if(auto dialog=qobject_cast<QFileDialog*>(app.activeModalWidget())){
            dialog->selectFile(synced+"/私人.png");
            QTimer::singleShot(20,[&]{
                if(auto box=qobject_cast<QMessageBox*>(app.activeModalWidget())){
                    warned=box->text().contains("同步");box->reject();
                }
            });
            static_cast<QDialog*>(dialog)->accept();
        }
    });
    a.overlay.onDone("save",sample,sample.rect());QTest::qWait(50);
    CHECK(warned && QDir(synced).entryList(QDir::Files).isEmpty());
    g.mode=General::Automatic;g.directory="//host/share";
    CHECK(!a.settings.commit(p).isEmpty());
    g.directory=dir.path();g.prefix="../escape";
    CHECK(!a.settings.commit(p).isEmpty());
    g.prefix="截图";g.directory=tmp.filePath("不可用");
    CHECK(a.settings.commit(p).isEmpty());
    CHECK(QDir().rmdir(g.directory));
    QFile blocker(g.directory);CHECK(blocker.open(QIODevice::WriteOnly));blocker.close();
    bool retried=false;
    QTimer::singleShot(20,[&]{
        if(auto box=qobject_cast<QMessageBox*>(app.activeModalWidget())){
            retried=blocker.remove();
            for(auto b:box->buttons())if(b->text()=="重试"){b->click();return;}
            box->reject();
        }
    });
    a.overlay.onDone("copy",sample,sample.rect());
    CHECK(retried && app.clipboard()->image()==sample && QDir(g.directory).entryList(QDir::Files).size()==1);
    CHECK(QImage(QDir(g.directory).filePath(QDir(g.directory).entryList(QDir::Files).first()))==sample);
    auto notifications=[]{
        QList<QWidget*> windows;
        for(auto w:qApp->topLevelWidgets())if(w->objectName()=="保存提示" && w->isVisible())windows<<w;
        return windows;
    };
    CHECK(notifications().isEmpty());
    g.notify=true;CHECK(a.settings.commit(p).isEmpty());
    a.overlay.onDone("save",sample,sample.rect());
    a.overlay.onDone("save",sample,sample.rect());
    CHECK(notifications().size()==1 && notifications().first()->testAttribute(Qt::WA_ShowWithoutActivating));
    CHECK(notifications().first()->findChild<QPushButton*>("打开所在文件夹"));
    a.beginCapture(sample,{});CHECK(notifications().isEmpty());
    QTest::keyClick(&a.overlay,Qt::Key_Escape);
    a.overlay.onDone("save",sample,sample.rect());
    QTest::qWait(2250);CHECK(notifications().isEmpty());
    CHECK(QDir(g.directory).entryList(QDir::Files).size()==4);
    // Even a user-selected file in the private folder must survive a history purge.
    g.directory=tmp.filePath("history");g.prefix="mochi";
    CHECK(a.settings.commit(p).isEmpty());
    a.overlay.onDone("save",sample,sample.rect());
    for(int i=0;i<22;i++)CHECK(a.history.record(sample,true));
    CHECK(a.history.files().size()==20 && QDir(g.directory).entryList(QDir::Files).size()==21);
    a.history.clear();
    CHECK(QDir(g.directory).entryList(QDir::Files).size()==1);
    g.directory=tmp.filePath("完成图");g.notify=false;
    CHECK(a.settings.commit(p).isEmpty());
    QImage screen(1000,600,QImage::Format_RGB32);screen.fill(Qt::white);
    a.beginCapture(screen,{});
    auto drag=[&](QPoint from,QPoint to){
        QTest::mousePress(&a.overlay,Qt::LeftButton,{},from);
        QTest::mouseRelease(&a.overlay,Qt::LeftButton,{},to);
    };
    drag({100,80},{699,379});
    a.overlay.findChild<QToolButton*>("矩形")->click();
    drag({150,130},{350,230});
    QTest::keyClick(&a.overlay,Qt::Key_Return);
    QDir finalDir(g.directory);
    auto finalFiles=finalDir.entryList(QDir::Files);
    CHECK(finalFiles.size()==1);
    QImage finalImage(finalDir.filePath(finalFiles.first()));
    CHECK(finalImage.size()==QSize(600,300) && finalImage.pixelColor(120,50)!=Qt::white);
    CHECK(finalImage.convertToFormat(QImage::Format_RGB32)==app.clipboard()->image().convertToFormat(QImage::Format_RGB32));
    return 0;
}

#include "assistant.h"
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#define CHECK(x) do{if(!(x)){qCritical()<<"FAIL"<<__LINE__<<#x;return 1;}}while(false)

int main(int argc,char **argv){
    QApplication app(argc,argv);app.setQuitOnLastWindowClosed(false);
    QTemporaryDir temp;
    CHECK(temp.isValid() && app.platformName()=="offscreen");
    QSettings run(temp.filePath("login.ini"),QSettings::IniFormat);
    run.setValue("Other","unrelated");run.sync();
    const auto config=temp.filePath("profile.json");
    const QString key="Nuomi.Mochi";
    const QString command="\""+QDir::toNativeSeparators(app.applicationFilePath())+"\" --login";
    Profile p;p.captureKey.clear();p.pinKey.clear();p.general.hidden=true;
    CHECK(p.save(config));
    {
        Assistant a(temp.path(),[]{return false;},&run);
        a.start();CHECK(!a.pet.isVisible() && !a.settings.isVisible());
        a.perform("show");CHECK(a.pet.isVisible());
        p.general.login=true;CHECK(a.settings.commit(p).isEmpty());
        run.sync();CHECK(run.value(key).toString()==command);
        CHECK(Profile::load(config).general.login);
    }
    QString missing="\""+QDir::toNativeSeparators(temp.filePath("旧 目录/Mochi.exe"))+"\" --login";
    run.setValue(key,missing);run.sync();
    {
        Assistant a(temp.path(),[]{return false;},&run);
        QTimer::singleShot(0,[]{
            if(auto box=qobject_cast<QMessageBox*>(qApp->activeModalWidget()))
                box->button(QMessageBox::Yes)->click();
        });
        a.start();QTest::qWait(50);
        run.sync();CHECK(run.value(key).toString()==command);
        CHECK(!a.pet.isVisible());
        p.general.login=false;CHECK(a.settings.commit(p).isEmpty());
        run.sync();CHECK(!run.contains(key) && run.value("Other")=="unrelated");
        p.general.login=true;CHECK(a.settings.commit(p).isEmpty());
    }
    run.remove(key);run.sync();
    {
        Assistant a(temp.path(),[]{return false;},&run);
        a.start();a.perform("settings");
        auto current=a.settings.value();
        CHECK(!current.general.login);
        CHECK(a.settings.commit(current).isEmpty());
        run.sync();CHECK(!run.contains(key));
        run.setValue(key,"another program");run.sync();
        current.general.login=true;
        CHECK(!a.settings.commit(current).isEmpty());
        run.sync();CHECK(run.value(key)=="another program" && !Profile::load(config).general.login);
        run.remove(key);run.sync();
        CHECK(QFile::rename(config,config+".bak") && QDir().mkdir(config));
        CHECK(!a.settings.commit(current).isEmpty());
        run.sync();CHECK(!run.contains(key) && run.value("Other")=="unrelated");
    }
}

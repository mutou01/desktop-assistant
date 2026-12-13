#include "assistant.h"
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>

#define CHECK(x) do{if(!(x)){qCritical()<<"FAIL"<<__LINE__<<#x;return 1;}}while(false)

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    QTemporaryDir temp;
    QDir out(app.arguments().value(1,"preferences-frames"));
    CHECK(temp.isValid() && out.mkpath("."));
    QString config=temp.filePath("profile.json");
    QFile old(config);
    CHECK(old.open(QIODevice::WriteOnly));
    old.write(R"({"scenes":[{"name":"开发"}],"captureKey":"","pinKey":"","magnifier":false})");
    old.close();
    Assistant a(temp.path(),[]{return false;});
    auto &s=a.settings;
    auto open=[&]{s.openPage(Profile::load(config),3);QTest::qWait(50);};
    auto click=[&](QString id){s.findChild<QPushButton*>(id)->click();};
    open();
    auto nav=s.findChild<QListWidget*>("nav");
    CHECK(nav && nav->count()==4 && nav->item(3)->text().trimmed()=="设置");
    auto scroll=s.findChild<QScrollArea*>("常规设置");
    auto dir=s.findChild<QLineEdit*>("保存位置"),prefix=s.findChild<QLineEdit*>("文件名前缀");
    auto mode=s.findChild<QComboBox*>("保存方式"),format=s.findChild<QComboBox*>("图片格式");
    auto quality=s.findChild<QSpinBox*>("JPG 质量");
    auto preview=s.findChild<QLabel*>("文件名预览");
    auto flag=[&](QString id){return s.findChild<QCheckBox*>(id);};
    CHECK(scroll && dir && prefix && mode && format && quality && preview);
    CHECK(mode->count()==3 && mode->currentIndex()==0);
    const auto location=QDir::fromNativeSeparators(dir->text());
    CHECK(QDir::isAbsolutePath(location) && location.endsWith("/MochiScreenshots"));
    const auto pictures=QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if(pictures.toLatin1()!=pictures.toUtf8())
        CHECK(location==QDir::homePath()+"/Pictures/MochiScreenshots");
    CHECK(prefix->text()=="mochi" && preview->text().contains("mochi-") && preview->text().endsWith(".png"));
    CHECK(s.value().general.directory.isEmpty());
    General legacy=General::read({{"prefix","糯米"},{"directory","D:/自选"}});
    CHECK(legacy.prefix=="mochi" && legacy.directory=="D:/自选");
    CHECK(General::read({{"prefix","项目"}}).prefix=="项目");
    legacy.prefix="糯米";
    CHECK(General::read(legacy.json()).prefix=="糯米");
    CHECK(format->currentText()=="PNG" && !quality->isVisible() && quality->value()==95);
    CHECK(!flag("开机自动启动")->isChecked() && !flag("启动时隐藏桌宠")->isChecked());
    CHECK(flag("保存成功提示")->isChecked() && !flag("截图完成提示音")->isChecked());
    CHECK(s.grab().save(out.filePath("settings.png")));
    format->setCurrentText("JPG");quality->setValue(86);
    prefix->setText("样张");
    CHECK(quality->isVisible() && preview->text().contains("样张-") && preview->text().endsWith(".jpg"));
    s.resize(840,530);QTest::qWait(60);
    auto save=s.findChild<QPushButton*>("保存设置");
    auto footer=save->mapTo(&s,QPoint());
    CHECK(scroll->horizontalScrollBar()->maximum()==0 && scroll->verticalScrollBar()->maximum()>0);
    scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
    CHECK(save->mapTo(&s,QPoint())==footer && s.grab().save(out.filePath("small.png")));
    click("取消");open();
    CHECK(prefix->text()=="mochi" && format->currentText()=="PNG");
    dir->setText(temp.filePath("截图"));prefix->setText("项目");mode->setCurrentIndex(2);
    format->setCurrentText("JPG");quality->setValue(86);
    flag("按日期分文件夹")->setChecked(true);flag("启动时隐藏桌宠")->setChecked(true);
    click("保存设置");CHECK(!s.isVisible());open();
    CHECK(QDir::fromNativeSeparators(dir->text())==temp.filePath("截图") && prefix->text()=="项目");
    CHECK(mode->currentIndex()==2 && quality->value()==86 && format->currentText()=="JPG");
    CHECK(flag("按日期分文件夹")->isChecked() && flag("启动时隐藏桌宠")->isChecked());
    click("恢复默认位置");
    CHECK(QDir::fromNativeSeparators(dir->text())==location && prefix->text()=="项目");
    dir->setText(temp.path());
    QTimer::singleShot(0,[]{if(auto box=qobject_cast<QMessageBox*>(qApp->activeModalWidget()))
        box->button(QMessageBox::Yes)->click();});
    click("恢复本页默认设置");
    CHECK(mode->currentIndex()==0 && prefix->text()=="mochi" && !flag("启动时隐藏桌宠")->isChecked());
    CHECK(QDir::fromNativeSeparators(dir->text())==location);
    CHECK(!s.value().magnifier && s.value().scenes.first().name=="开发");
    click("取消");open();CHECK(mode->currentIndex()==2);
    dir->clear();click("保存设置");CHECK(s.isVisible());
    click("取消");open();
    dir->setText("C:/OneDrive/照片");
    CHECK(s.findChild<QLabel*>("路径提示") && s.findChild<QLabel*>("路径提示")->isVisible());
    click("取消");
    s.hide();
    QImage sample(240,180,QImage::Format_RGB32);sample.fill(Qt::green);
    a.overlay.onDone("save",sample,sample.rect());
    QTest::qWait(90);
    QWidget *notice=nullptr;
    for(auto w:app.topLevelWidgets())if(w->objectName()=="保存提示" && w->isVisible())notice=w;
    CHECK(notice && notice->grab().save(out.filePath("saved.png")));
    return 0;
}

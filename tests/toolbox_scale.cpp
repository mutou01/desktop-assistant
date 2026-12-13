#include "settings.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFrame>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QStyleHints>
#include <QTableWidget>
#include <QSpinBox>
#include <QTest>

#define CHECK(x) do{if(!(x)){qCritical()<<"FAIL"<<__LINE__<<#x;return 1;}}while(false)

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    QDir out(app.arguments().value(1,"scale-frames"));
    CHECK(out.mkpath("."));
    Settings s;
    Profile p;
    p.scenes={{"开发",{},{{"C:/Apps/Editor.exe","--new-window",500,true},
                            {"C:/Users/Developer/AppData/Local/Programs/Workspace/Workspace.exe",{},0,true}}}};
    s.openPage(p,3);
    QTest::qWait(80);
    auto side=s.findChild<QFrame*>("side");
    auto nav=s.findChild<QListWidget*>("nav");
    auto dir=s.findChild<QLineEdit*>("保存位置");
    auto prefix=s.findChild<QLineEdit*>("文件名前缀");
    auto save=s.findChild<QPushButton*>("保存设置");
    auto scroll=s.findChild<QScrollArea*>("常规设置");
    CHECK(side && nav && dir && prefix && save && scroll);
    const auto base=s.size();
    const auto baseButton=save->size();
    const auto baseField=dir->size();
    const auto baseRow=nav->visualItemRect(nav->item(0)).height();
    CHECK(base==QSize(930,590) && side->width()==166 && dir->font().pixelSize()==14);
    qInfo()<<"screens"<<app.screens().size()<<"available"<<s.screen()->availableGeometry();
    CHECK(s.grab().save(out.filePath("normal.png")));
    auto checkFrame=[&]{
        const auto start=side->mapTo(&s,QPoint());
        const auto end=save->mapTo(&s,QPoint(save->width(),save->height()));
        const int right=s.width()-end.x(),bottom=s.height()-end.y();
        qInfo()<<"outer gaps (L,T,R,B)"<<start.x()<<start.y()<<right<<bottom;
        return start.x()>=12 && start.y()>=12 && right>=12 && bottom>=12 &&
            start.x()<=s.width()*.03 && right<=s.width()*.03 &&
            start.y()<=s.height()*.03 && bottom<=s.height()*.05 &&
            qAbs(s.height()-side->height()-2*start.y())<=1;
    };
    for(int i=0;i<2;++i){
        s.showMaximized();QTest::qWait(150);
        CHECK(s.isMaximized());
        qInfo()<<"maximized"<<s.size()<<"side"<<side->size()<<"font"<<dir->font().pixelSize();
        if(i==0){
            CHECK(s.grab().save(out.filePath("maximized.png")));
            nav->setCurrentRow(0);QTest::qWait(80);
            const auto scene=s.grab();
            CHECK(scene.save(out.filePath("scene-maximized.png")));
            CHECK(scene.scaledToWidth(1440,Qt::SmoothTransformation).save(out.filePath("scene-preview.png")));
            auto grid=s.findChild<QTableWidget*>();
            qInfo()<<"table"<<grid->size()<<"path column"<<grid->columnWidth(0);
            CHECK(checkFrame());
            if(s.width()>=3800 && s.height()>=1950){
                CHECK(grid->width()>2800 && grid->height()>900 && grid->columnWidth(0)>1500);
                CHECK(side->width()>=630 && side->width()<=720);
            }
            nav->setCurrentRow(3);QTest::qWait(60);
        }
        if(s.width()>=1395 && s.height()>=885)
            CHECK(side->width()>=249 && dir->font().pixelSize()>=21);
        if(i==0)prefix->setText("draft42");
        s.showNormal();
        // Wait for the Windows restore animation and nested scroll layout to finish.
        const bool restored=QTest::qWaitFor([&]{return !s.isMaximized() && s.size()==base &&
            side->width()==166 && save->size()==baseButton && dir->size()==baseField;},2000);
        if(!restored){
            qCritical()<<"restore"<<s.size()<<side->width()<<baseButton<<save->size()<<baseField<<dir->size()
                       <<scroll->widget()->size()<<scroll->widget()->minimumSize()<<scroll->verticalScrollBar()->maximum();
            s.grab().save(out.filePath("restore-error.png"));
        }
        CHECK(restored);
        CHECK(s.size()==base && side->width()==166 && save->size()==baseButton);
        CHECK(dir->size()==baseField && prefix->text()=="draft42");
    }
    // A larger-than-screen window can be measured without moving the user's desktop.
    s.hide();s.setAttribute(Qt::WA_DontShowOnScreen);s.show();
    struct Example{QSize window;int sideWidth,fontSize;double factor;};
    for(auto example:{Example{{1920,974},343,23,1.65},Example{{2560,1298},457,31,2.2},
                      Example{{3840,2000},685,42,3},Example{{1860,1500},332,28,2},
                      Example{{1900,590},232,14,1},Example{{930,590},166,14,1}}){
        s.resize(example.window);QTest::qWait(70);
        qInfo()<<s.size()<<side->size()<<dir->font().pixelSize()<<dir->size()<<save->size();
        CHECK(s.size()==example.window && qAbs(side->width()-example.sideWidth)<=1);
        CHECK(dir->font().pixelSize()==example.fontSize && save->font().pixelSize()==example.fontSize);
        const auto factor=example.factor;
        CHECK(checkFrame());
        CHECK(dir->width()>=baseField.width()*factor-14 && dir->width()>=s.width()*.55);
        CHECK(qAbs(save->height()-baseButton.height()*factor)<7);
        CHECK(qAbs(nav->visualItemRect(nav->item(0)).height()-baseRow*factor)<7);
        CHECK(scroll->horizontalScrollBar()->maximum()==0 && nav->verticalScrollBar()->maximum()==0);
        CHECK(prefix->text()=="draft42" && nav->currentRow()==3);
        CHECK(s.grab().save(out.filePath(QString("settings-%1.png").arg(s.width()))));
    }
    s.resize(3840,2001);QTest::qWait(80);
    auto changePage=[&](int index){
        auto target=nav->visualItemRect(nav->item(index)).center();
        QTest::mouseClick(nav->viewport(),Qt::LeftButton,{},target);
        QTest::qWait(80);
        const auto page=s.grab();
        return checkFrame() && nav->currentRow()==index && page.save(out.filePath(QString("page-%1.png").arg(index))) &&
            page.scaledToWidth(930,Qt::SmoothTransformation).save(out.filePath(QString("preview-%1.png").arg(index)));
    };
    CHECK(changePage(2));
    auto smart=s.findChild<QCheckBox*>("智能选区");
    CHECK(smart && smart->isVisible() && smart->font().pixelSize()==42);
    QTest::mouseClick(smart,Qt::LeftButton,{},QPoint(35,smart->height()/2));
    CHECK(!smart->isChecked());
    CHECK(changePage(1));
    auto groups=s.findChild<QComboBox*>("启动场景列表");
    for(auto combo:s.findChildren<QComboBox*>())
        if(combo->isVisible())CHECK(combo->font().pixelSize()==42 && combo->height()>=90);
    CHECK(changePage(0));
    auto table=s.findChild<QTableWidget*>();
    CHECK(groups->isVisible() && table->isVisible() && table->rowCount()==2);
    CHECK(table->rowHeight(0)==120 && table->columnWidth(2)==336 && table->columnWidth(3)==309);
    auto skip=table->item(0,3);
    const auto center=table->visualItemRect(skip).center();
    QTest::mouseClick(table->viewport(),Qt::LeftButton,{},center+QPoint(20,0));
    CHECK(skip->checkState()==Qt::Unchecked);
    QTest::mouseClick(table->viewport(),Qt::LeftButton,{},center+QPoint(35,0));
    CHECK(skip->checkState()==Qt::Unchecked);
    auto delay=qobject_cast<QSpinBox*>(table->cellWidget(0,2));
    CHECK(delay && delay->font().pixelSize()==42);
    QTest::mouseClick(delay,Qt::LeftButton,{},QPoint(delay->width()-28,36));
    CHECK(delay->value()==600);
    CHECK(changePage(3));
    CHECK(prefix->text()=="draft42" && !s.value().smartSelect);
    auto format=s.findChild<QComboBox*>("图片格式");
    const auto image=format->grab().toImage();
    QRect arrow;
    for(int x=image.width()-75;x<image.width();++x)
        for(int y=image.height()/4;y<image.height()*3/4;++y)
            if(qGray(image.pixel(x,y))<155)arrow|=QRect(x,y,1,1);
    qInfo()<<"format arrow"<<arrow;
    CHECK(arrow.width()>=21 && arrow.height()>=10 && arrow.right()<image.width()-10);
    s.resize(840,530);QTest::qWait(80);
    qInfo()<<"restored"<<side->width()<<table->rowHeight(0)<<table->columnWidth(2);
    CHECK(side->width()==166 && table->rowHeight(0)==40 && table->columnWidth(2)==112);
    CHECK(scroll->horizontalScrollBar()->maximum()==0 && save->isVisible());
    // Exercise intermediate sizes without a pause for a delayed resize handler.
    prefix->setSelection(1,3);
    QElapsedTimer timer;timer.start();
    for(int step=0;step<=40;++step){
        int progress=20-qAbs(20-step);
        s.resize(930+93*progress,590+59*progress);
        QApplication::processEvents();
        CHECK(qAbs(side->width()-(166+16.6*progress))<=1);
        CHECK(prefix->text()=="draft42" && prefix->selectedText()=="raf");
        CHECK(save->isVisible() && s.rect().contains(save->mapTo(&s,save->rect().bottomRight())));
        CHECK(scroll->horizontalScrollBar()->maximum()==0);
    }
    qInfo()<<"41 resize steps (ms)"<<timer.elapsed();
    CHECK(save->size()==baseButton && dir->size()==baseField);
    return 0;
}

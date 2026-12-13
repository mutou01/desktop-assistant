#include "assistant.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QLabel>
#include <QScreen>
#include <QStyle>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>
#include <dwmapi.h>
#include <cstdio>

static bool inspect(QComboBox *box,QString path,int choice){
    if(!box || !box->isVisible() || choice>=box->count()){qWarning()<<"unavailable"<<path;return false;}
    box->showPopup();
    QTest::qWait(350);
    auto *view=box->view();
    auto *viewport=view->viewport();
    if(!viewport->isVisible()){qWarning()<<"popup hidden"<<path;return false;}
    DwmFlush();
    // Read the actual popup on the desktop, as offscreen painting uses different font metrics.
    const auto image=grabPixels({viewport->mapToGlobal(QPoint()),viewport->size()});
    bool ok=image.save(path) && box->screen()->availableGeometry().contains(view->window()->geometry());
    std::printf("%s dpi=%.0f count=%d\n",qPrintable(path),box->screen()->logicalDotsPerInch(),box->count());
    for(int i=0;i<box->count();++i){
        const auto index=box->model()->index(i,0);
        const auto bounds=view->visualRect(index);
        const auto row=bounds.intersected(image.rect());
        if(row.width()<10 || row.height()!=bounds.height()){ok=false;continue;}
        // Compare to the row's own background so selected text is checked too.
        const int bg=qGray(image.pixel(row.right()-5,row.center().y()));
        QRect ink;
        for(int y=row.top();y<=row.bottom();++y)
            for(int x=row.left()+4;x<=row.right()-4;++x)
                if(qAbs(qGray(image.pixel(x,y))-bg)>80)ink|=QRect(x,y,1,1);
        // Compare painted glyphs to their ink bounds. Side bearings grow at larger scales.
        const auto expected=view->fontMetrics().tightBoundingRect(box->itemText(i)).width();
        const bool fits=row.height()>=32 && ink.height()>=11 && ink.left()>=10 &&
            row.contains(ink.adjusted(-4,-4,4,4)) &&
            ink.width()>=expected-5 &&
            view->indexAt(row.center())==index;
        std::printf(" row=%d height=%d ink=%dx%d fits=%d\n",i,row.height(),ink.width(),ink.height(),int(fits));
        ok&=fits;
    }
    auto target=view->visualRect(box->model()->index(choice,0)).center();
    QTest::mouseClick(viewport,Qt::LeftButton,{},target);
    QTest::qWait(80);
    ok&=box->currentIndex()==choice && !viewport->isVisible();
    box->hidePopup();
    return ok;
}

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    QDir out(app.arguments().value(1,"dropdown-frames"));
    QTemporaryDir tmp;
    if(!tmp.isValid() || !out.mkpath("."))return 2;
    Assistant assistant(tmp.path(),[]{return false;});
    auto &settings=assistant.settings;
    Profile p;
    settings.openPage(p,1);
    QTest::qWait(200);
    const auto expected=app.arguments().value(2);
    bool versionOk=false;
    for(auto *label:settings.findChildren<QLabel*>()){
        if(!label->text().contains("本机运行"))continue;
        const auto shown=label->text().simplified().section(' ',-1);
        std::printf("displayed=%s application=%s expected=%s\n",qPrintable(shown),
                    qPrintable(app.applicationVersion()),qPrintable(expected));
        auto badge=settings.grab(QRect(label->mapTo(&settings,QPoint()),label->size())).toImage();
        QRect ink;
        for(int y=0;y<badge.height();++y)
            for(int x=0;x<badge.width();++x)
                if(qGray(badge.pixel(x,y))<150)ink|=QRect(x,y,1,1);
        std::printf("version ink=%dx%d\n",ink.width(),ink.height());
        versionOk=!expected.isEmpty() && shown==expected && app.applicationVersion().section('.',0,2)==expected &&
            label->isVisible() && label->fontMetrics().horizontalAdvance(label->text())<=label->width() &&
            badge.save(out.filePath("version.png")) && ink.width()>=label->fontMetrics().horizontalAdvance(label->text())-5 &&
            ink.height()>=10 && ink.height()<badge.height();
    }
    QComboBox *energy=nullptr,*dbl=nullptr,*groups=nullptr;
    for(auto *box:settings.findChildren<QComboBox*>()){
        if(box->findData("capture")>=0)dbl=box;
        else if(box->currentText().contains("陪伴"))energy=box;
        else if(box->objectName()=="启动场景列表")groups=box;
    }
    bool ok=inspect(energy,out.filePath("energy.png"),2);
    ok&=inspect(dbl,out.filePath("double-click.png"),4);
    auto result=settings.value();
    ok&=result.energy==2 && result.doubleClick=="settings";
    p.scenes={{"开发与调试工作区",{},{}},{"阅读",{},{}},{"日常办公",{},{}}};
    settings.openPage(p,0);
    QTest::qWait(150);
    ok&=inspect(groups,out.filePath("scenes.png"),1);
    ok&=settings.findChild<QLineEdit*>("场景名称")->text()=="阅读";
    settings.openPage(p,3);
    QTest::qWait(150);
    ok&=inspect(settings.findChild<QComboBox*>("保存方式"),out.filePath("save-mode.png"),2);
    ok&=inspect(settings.findChild<QComboBox*>("图片格式"),out.filePath("save-format.png"),1);
    settings.showMaximized();QTest::qWait(180);
    auto mode=settings.findChild<QComboBox*>("保存方式");
    ok&=inspect(mode,out.filePath("max-save-mode.png"),1);
    ok&=mode->view()->font().pixelSize()==mode->font().pixelSize();
    settings.openPage(p,1);QTest::qWait(120);
    ok&=inspect(dbl,out.filePath("max-double-click.png"),2);
    settings.showNormal();QTest::qWait(150);
    ok&=inspect(dbl,out.filePath("restored-double-click.png"),1);
    return ok && versionOk?0:1;
}

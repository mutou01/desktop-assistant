#include "floating.h"
#include "capture.h"
#include "assistant.h"
#include <QTemporaryDir>
#include <windows.h>
#include <dwmapi.h>
#include <QApplication>
#include <QDir>
#include <QMenu>
#include <QScreen>
#include <QStyle>
#include <QStyleHints>
#include <QTest>
#include <cstdio>

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    app.setQuitOnLastWindowClosed(false);
    app.setWindowIcon(QIcon(catPortrait()));
    QTemporaryDir tmp;
    Profile prefs;
    prefs.pinKey.clear();prefs.captureKey.clear();
    prefs.save(tmp.filePath("profile.json"));
    Assistant assistant(tmp.path(),[]{return false;});
    assistant.start();
    assistant.pet.toggleMenu();
    QTest::qWait(60);
    assistant.pet.closeMenu();
    QDir output(app.arguments().value(1,"pin-frames"));
    if(!output.mkpath("."))return 2;
    auto available=app.primaryScreen()->availableGeometry();
    bool ok=true;
    for(int i=0;i<2;i++){
        QImage source(i?72:620,i?54:600,QImage::Format_RGB32);
        source.fill(Qt::white);
        Pin pin(source);
        pin.move(i?available.bottomRight()-pin.rect().bottomRight()-QPoint(3,3)
                  :available.center()-pin.rect().center());
        pin.show();QTest::qWait(80);
        bool observed=false;
        QTimer::singleShot(350,&pin,[&]{
            auto *menu=qobject_cast<QMenu*>(app.activePopupWidget());
            if(!menu)return;
            observed=true;

            DwmFlush();
            // Native high-DPI text can differ from the result of QWidget::grab().
            auto shot=grabPixels(menu->geometry());
            if(shot.isNull()){ok=false;menu->close();return;}
            ok&=shot.save(output.filePath(QString("menu-%1.png").arg(i)));
            auto rows=menu->actions();
            std::printf("popup=%dx%d DPI=%.0f fontPx=%d fontPt=%.1f\n",menu->width(),menu->height(),
                menu->screen()->logicalDotsPerInch(),menu->font().pixelSize(),menu->font().pointSizeF());
            std::printf("available %d,%d %dx%d popup %d,%d in bounds=%d\n",available.x(),available.y(),available.width(),available.height(),menu->x(),menu->y(),int(available.contains(menu->geometry())));
            ok&=available.contains(menu->geometry()) && menu->width()>=160 && rows.size()==3;
            const QStringList labels={"复制","另存为","关闭贴图"};
            for(int j=0;j<rows.size();j++){
                const auto r=menu->actionGeometry(rows[j]);
                auto metrics=QFontMetrics(rows[j]->font().resolve(menu->font()),menu);
                // Measure actual dark glyphs, not just the original unelided action strings.
                QRect ink;
                for(int y=r.top()+1;y<r.bottom();++y)
                    for(int x=r.left()+4;x<=r.right()-4;++x)
                        if(qGray(shot.pixel(x,y))<150)ink|=QRect(x,y,1,1);
                std::printf("  row=%d box=%dx%d ink=%dx%d requiredWidth=%d\n",
                    j,r.width(),r.height(),ink.width(),ink.height(),metrics.horizontalAdvance(labels.value(j)));
                ok&=rows[j]->text().startsWith(labels.value(j)) && r.height()>=36 &&
                    r.contains(ink.adjusted(-6,-4,6,4)) && ink.width()>=metrics.horizontalAdvance(labels.value(j))-5 &&
                    ink.height()>=12 && menu->actionAt(r.center())==rows[j];
            }
            if(i && rows.size()==3)QTest::mouseClick(menu,Qt::LeftButton,{},menu->actionGeometry(rows[2]).center());
            else QTest::keyClick(menu,Qt::Key_Escape);
        });
        QTest::mouseClick(&pin,Qt::RightButton);
        std::printf("observed=%d visible=%d prior checks=%d\n",int(observed),int(pin.isVisible()),int(ok));
        ok&=observed && pin.isVisible()==(i==0);
        pin.close();
    }
    return ok?0:1;
}

#include "pet.h"
#include "capture.h"
#include <QApplication>
#include <QDir>
#include <QScreen>
#include <QTest>
#include <windows.h>
#include <dwmapi.h>
#include <cstdio>
#include <QTemporaryDir>

static QRect outline(QWidget *widget){
    const auto image=widget->grab().toImage();
    QRect bounds;
    for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x)
        if(image.pixelColor(x,y).alpha()>128)bounds|=QRect(x,y,1,1);
    return bounds;
}

// QWidget::grab() omits native window shadows. Compare the composited screen
// with a solid test window, including a margin OUTSIDE the transparent popup.
int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    QDir output(app.arguments().value(1,"ring-frames"));
    if(!output.mkpath("."))return 2;
    QWidget board(nullptr,Qt::Tool|Qt::WindowStaysOnTopHint|Qt::FramelessWindowHint);
    board.setFixedSize(656,656);
    board.move(app.primaryScreen()->availableGeometry().center()-board.rect().center());
    Pet pet;
    bool failed=false;
    for(int size:{196,124}){
        pet.setFixedSize(size,size);
        pet.apply(Profile{});
        for(QColor color:{QColor(Qt::white),QColor("#27324a")}){
            board.setStyleSheet("background:"+color.name());
            board.show();board.raise();
            pet.move(board.geometry().center()-pet.rect().center());
            pet.show();
            QTest::qWait(120);
            const auto before=outline(&pet);
            QTest::mouseClick(&pet,Qt::LeftButton);
            QTest::qWait(180);DwmFlush();
            QWidget *ring=pet.ringButton("capture")->window();
            auto center=pet.ringButton("");
            if(!center || center->size()!=pet.size() || center->mapToGlobal(QPoint())!=pet.pos()){
                qCritical()<<"ring center"<<(center?center->size():QSize{})<<"pet"<<pet.size();return 8;
            }
            const auto after=outline(center);
            if(qAbs(before.width()-after.width())>2 || qAbs(before.height()-after.height())>4)return 9;
            auto frame=center->grab().toImage();
            QTest::qWait(420);
            if(frame==center->grab().toImage())return 10;
            if(!pet.menuVisible() || !board.geometry().contains(ring->geometry().adjusted(-12,-12,12,12)))return 3;
            const auto style=GetClassLongPtrW(reinterpret_cast<HWND>(ring->winId()),GCL_STYLE);
            auto box=ring->geometry().adjusted(-12,-12,12,12);
            QImage pixels=grabPixels(box);
            if(pixels.isNull() || pixels.pixelColor(0,0)!=color)return 4;
            int right=0,bottom=0,other=0;
            const int w=pixels.width(),h=pixels.height();
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                if(pixels.pixelColor(x,y)==color)continue;
                if(x>=w-14)++right;
                if(y>=h-14)++bottom;
                if(x<14 || y<14)++other;
            }
            const bool nativeShadow=(style&CS_DROPSHADOW)!=0;
            std::printf("size=%d background=%s shadow=%d right=%d bottom=%d other=%d\n",
                        size,qPrintable(color.name()),int(nativeShadow),right,bottom,other);
            failed|=nativeShadow||right||bottom||other;
            // Confirm the visible buttons and central cat are in the test image.
            if(pixels.pixelColor(w/2,h/2)==color || pixels.pixelColor(w/2,12+size/3)==color)return 5;
            if(!pixels.save(output.filePath(QString("ring-%1-%2.png").arg(size).arg(color.name().mid(1)))))return 6;
            pet.closeMenu();
            if(pet.menuVisible())return 7;
        }
    }
    QTemporaryDir tmp;
    Profile profile;profile.skin=tmp.filePath("cat.png");
    QImage skin(200,80,QImage::Format_ARGB32);skin.fill(Qt::red);
    if(!tmp.isValid() || !skin.save(profile.skin))return 11;
    pet.apply(profile);
    auto before=outline(&pet);
    pet.toggleMenu();
    if(outline(pet.ringButton("")).size()!=before.size())return 12;
    pet.closeMenu();
    profile.skin.clear();profile.ring.clear();
    for(int i=1;i<=8;++i){
        const QString name=QString("item%1").arg(i);
        profile.scenes<<Scene{name,{},{}};
        profile.ring<<"scene:"+name;
        pet.apply(profile);
        auto center=pet.ringButton("");
        for(auto id:profile.ring){
            auto b=pet.ringButton(id);
            if(!b || b->geometry().intersects(center->geometry())){
                qCritical()<<"overlap"<<i<<id;return 13;
            }
        }
    }
    return failed?1:0;
}

#include "pet.h"
#include <QApplication>
#include <QDir>
#include <QPainter>
#include <QTest>
#include <cstdio>

// Count isolated marks in the upper left of the actual transparent widget.
// A missing stroke, clipped cap, or a letter touching the ear must fail.
static bool intact(QImage frame){
    const int span=frame.width();
    int marks=0;
    for(int y=0;y<span;y++)for(int x=0;x<span;x++){
        if(frame.pixelColor(x,y).alpha()<32)continue;
        QList<QPoint> todo{{x,y}};
        QRect bounds(x,y,1,1);
        int area=0;
        while(!todo.empty()){
            auto point=todo.takeLast();
            if(!frame.rect().contains(point)||frame.pixelColor(point).alpha()<32)continue;
            frame.setPixelColor(point,Qt::transparent);
            ++area;
            bounds|=QRect(point,QSize(1,1));
            for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
                todo.append(point+QPoint(dx,dy));
        }
        if(bounds.top()<2||bounds.left()<2)return false;
        if(bounds.right()<span/3 && bounds.bottom()<span/4 && area>14
            && bounds.height()>=6 && bounds.width()>=6)++marks;
    }
    return marks==2;
}

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    QDir output(QCoreApplication::arguments().value(1,"pet-frames"));
    if(!output.mkpath("."))return 2;
    Pet pet;
    pet.apply(Profile{});
    pet.setFixedSize(196,196);
    if(!catPortrait(196).save(output.filePath("awake.png")))return 2;
    QTest::qWait(60100);
    int failed=0,total=0;
    for(int phase=0;phase<5;phase++){
        for(int size:{124,160,196}){
            pet.setFixedSize(size,size);
            for(int dpi:{96,144,192,240}){
                QImage frame(size,size,QImage::Format_ARGB32_Premultiplied);
                frame.setDotsPerMeterX(qRound(dpi/0.0254));
                frame.setDotsPerMeterY(qRound(dpi/0.0254));
                frame.fill(Qt::transparent);
                pet.render(&frame);
                if(phase==0){
                    auto name=QString("sleep-%1-%2.png").arg(size).arg(dpi);
                    if(!frame.save(output.filePath(name)))return 2;
                }
                if(!intact(frame)){
                    ++failed;
                    if(phase==0)std::printf("FAIL size=%d dpi=%d\n",size,dpi);
                }
                ++total;
            }
        }
        QTest::qWait(700);
    }
    std::printf("Sleep frames: %d/%d passed\n",total-failed,total);
    return failed?1:0;
}

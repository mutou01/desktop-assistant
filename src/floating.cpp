#include "floating.h"
#include "output.h"
#include "pet.h"
#include "capture.h"
#include <QPainter>
#include "menu.h"
#include <QScreen>
#include <QMessageBox>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <windows.h>

Pin::Pin(QImage value):QWidget(nullptr,Qt::Tool|Qt::WindowStaysOnTopHint|Qt::FramelessWindowHint),
    image(std::move(value)){
    setWindowTitle("糯米贴图");setCursor(Qt::OpenHandCursor);
    setToolTip("拖动移动 · 滚轮缩放 · 右键更多 · 双击关闭");
    auto size=image.size();
    auto bounds=screen()->availableSize()*0.87;
    if(size.width()>bounds.width() || size.height()>bounds.height())size.scale(bounds,Qt::KeepAspectRatio);
    resize(size);
}
void Pin::paintEvent(QPaintEvent*){
    QPainter p(this);p.setRenderHint(QPainter::SmoothPixmapTransform);p.drawImage(rect(),image);
    p.setPen(QColor("#319d82"));p.drawRect(rect().adjusted(0,0,-1,-1));
}
void Pin::mousePressEvent(QMouseEvent *e){
    delta=e->globalPosition().toPoint()-pos();
    if(e->button()!=Qt::RightButton)return;
    QMenu menu;
    QPoint at=e->globalPosition().toPoint();
    auto *display=QGuiApplication::screenAt(at);
    if(!display)display=screen();
    styleMenu(menu,display);
    menu.addAction("复制",[this]{copyPrivate(image);});
    menu.addAction("另存为",[this]{if(save)save(image,true);});
    menu.addAction("关闭贴图",[this]{close();});
    const QRect bounds=display->availableGeometry();
    const QSize popup=menu.sizeHint().expandedTo(menu.minimumSize());
    if(at.x()+popup.width()>bounds.right()+1)at.rx()-=popup.width();
    if(at.y()+popup.height()>bounds.bottom()+1)at.ry()-=popup.height();
    menu.exec(QPoint(qMax(at.x(),bounds.left()),qMax(at.y(),bounds.top())));
}
void Pin::mouseMoveEvent(QMouseEvent *e){
    if(e->buttons()&Qt::LeftButton)move(e->globalPosition().toPoint()-delta);
}
void Pin::mouseDoubleClickEvent(QMouseEvent*){close();}
void Pin::wheelEvent(QWheelEvent *e){
    double ratio=e->angleDelta().y()>0?1.1:1/1.1;
    double scale=qBound(0.03,width()*ratio/image.width(),6.);
    QSize dest=image.size()*scale;
    if(dest.width()<1||dest.height()<1||dest.height()>30000)return;
    QPoint at=e->position().toPoint();
    move(pos()+at-at*(double(dest.width())/width()));resize(dest);
}
void Pin::keyPressEvent(QKeyEvent *e){
    if(e->key()==Qt::Key_Escape)close();
    if(e->matches(QKeySequence::Copy))copyPrivate(image);
    if(e->matches(QKeySequence::Save) && save)save(image,false);
}
LongPanel::LongPanel():QWidget(nullptr,Qt::Tool|Qt::WindowStaysOnTopHint|Qt::FramelessWindowHint){
    setWindowTitle("糯米长截图");
    setStyleSheet("QWidget{background:#17322f;color:white;font:14px 'Microsoft YaHei UI'}"
        "QPushButton{padding:6px 10px;border-radius:6px;background:#29534c}"
        "QPushButton:hover{background:#18785b}");
    auto row=new QHBoxLayout(this);
    status=new QLabel;row->addWidget(status);
    for(auto pair:{std::pair{"复制","copy"},{"贴图","pin"},{"保存","save"},{"取消","cancel"}}){
        auto b=new QPushButton(pair.first);b->setObjectName(pair.first);row->addWidget(b);
        connect(b,&QPushButton::clicked,this,[this,id=pair.second]{finish(id);});
    }
    poll.setInterval(270);
    connect(&poll,&QTimer::timeout,this,[this]{frame(grabPixels(area));});
}
void LongPanel::start(QImage first,QRect region){
    area=region;page=std::make_unique<ScrollPage>(std::move(first));
    status->setText(QString("缓慢向下滚动  ·  %1 px").arg(area.height()));
    adjustSize();move(keepVisible(area.bottomLeft()+QPoint(0,8),size()));
    if(geometry().intersects(area))move(keepVisible(area.topLeft()-QPoint(0,height()+8),size()));
    show();
    if(QGuiApplication::platformName()=="windows"){
        bool excluded=SetWindowDisplayAffinity(reinterpret_cast<HWND>(winId()),0x11);
        if(!excluded && geometry().intersects(area)){
            finish("cancel");QMessageBox::information(nullptr,"长截图","请在选区上方或下方留出工具栏空间。");return;
        }
    }
    poll.start();
}
void LongPanel::frame(const QImage &image){
    if(page && page->append(image))status->setText(QString("已拼接  ·  %1 px").arg(page->image().height()));
}
void LongPanel::finish(QString op){
    poll.stop();hide();
    if(!page)return;
    auto value=op=="cancel"?QImage{}:page->image();page.reset();
    if(done)done(op,value,area);
}
void LongPanel::keyPressEvent(QKeyEvent *e){if(e->key()==Qt::Key_Escape)finish("cancel");}
void LongPanel::closeEvent(QCloseEvent*){finish("cancel");}

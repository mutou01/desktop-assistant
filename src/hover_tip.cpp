#include "hover_tip.h"
#include <QApplication>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QSpinBox>
#include <QTableWidget>
#include <windows.h>

namespace {
constexpr int textFlags=Qt::AlignCenter|Qt::TextWrapAnywhere;
}

HoverTip::HoverTip():QLabel(nullptr,Qt::ToolTip|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint|
                           Qt::WindowTransparentForInput|Qt::WindowDoesNotAcceptFocus){
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_TranslucentBackground);
    setAlignment(Qt::AlignCenter);
    setTextFormat(Qt::PlainText);
    expiry.setSingleShot(true);
    connect(&expiry,&QTimer::timeout,this,&QWidget::hide);
    qApp->installEventFilter(this);
}

void HoverTip::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QColor("#43806e"));
    p.setBrush(QColor("#193d36"));
    p.drawRoundedRect(QRectF(rect()).adjusted(.5,.5,-.5,-.5),9,9);
    p.setPen(QColor("#f6fffb"));
    p.drawText(contentsRect(),textFlags,text());
}

void HoverTip::present(QWidget *target,QPoint pos,const QString &message){
    auto *display=QGuiApplication::screenAt(pos);
    if(!display)display=target->screen();
    const auto area=display->availableGeometry().adjusted(6,6,-6,-6);
    const qreal scale=qBound(1.,display->logicalDotsPerInch()/96.,1.5);
    QFont face("Microsoft YaHei UI");
    face.setPixelSize(qRound(16*scale));
    setFont(face);
    setText(message);
    const int pad=qRound(16*scale);
    setContentsMargins(pad,0,pad,0);
    const int w=qMin(area.width(),qBound(qRound(68*scale),fontMetrics().horizontalAdvance(message)+2*pad,qRound(480*scale)));
    const int h=fontMetrics().boundingRect(0,0,w-2*pad,area.height(),textFlags,message).height()+qRound(18*scale);
    auto *anchor=target;
    if(qobject_cast<QSpinBox*>(anchor->parentWidget()))anchor=anchor->parentWidget();
    if(anchor->parentWidget() && (anchor->parentWidget()->objectName()=="tools" ||
                                  anchor->parentWidget()->objectName()=="annotationStyle"))
        anchor=anchor->parentWidget();
    QRect controls(anchor->mapToGlobal(QPoint()),anchor->size());
    if(anchor->objectName()=="tools" || anchor->objectName()=="annotationStyle"){
        auto *other=anchor->parentWidget()->findChild<QWidget*>(anchor->objectName()=="tools"?"annotationStyle":"tools");
        if(other && other->isVisible())controls=controls.united(QRect(other->mapToGlobal(QPoint()),other->size()));
    }
    const int x=qBound(area.left(),pos.x()-w/2,area.right()-w+1);
    const int gap=qRound(12*scale);
    clearance=qMax(GetSystemMetrics(SM_CYCURSOR),qRound(32*scale));
    const int above=qMin(controls.top(),pos.y()-clearance/2)-gap-h;
    const int below=qMax(controls.bottom(),pos.y()+clearance)+gap;
    int y=below;
    if(below+h>area.bottom()+1)y=above;
    if(y<area.top())y=pos.y()<area.center().y()?pos.y()+clearance+gap:pos.y()-clearance/2-gap-h;
    if(y<area.top() || y+h>area.bottom()+1){hide();return;}
    setGeometry(x,y,w,h);
    owner=target;
    show();
    expiry.start(6000);
}

bool HoverTip::eventFilter(QObject *object,QEvent *event){
    const auto type=event->type();
    if(type==QEvent::ToolTip){
        auto *target=qobject_cast<QWidget*>(object);
        if(!target)return false;
        auto *help=static_cast<QHelpEvent*>(event);
        auto message=target->toolTip();
        if(auto *spin=qobject_cast<QSpinBox*>(target->parentWidget());spin && message.isEmpty())
            message=spin->toolTip();
        if(auto *table=qobject_cast<QTableWidget*>(target->parentWidget());table && table->viewport()==target){
            auto *cell=table->itemAt(help->pos());
            message=cell && !cell->toolTip().isEmpty()?cell->toolTip():table->toolTip();
        }
        if(message.isEmpty())return false;
        present(target,help->globalPos(),message);
        event->accept();
        return true;
    }
    if(isVisible()){
        if((object==owner && (type==QEvent::Leave || type==QEvent::Hide)) ||
           type==QEvent::MouseButtonPress || type==QEvent::KeyPress || type==QEvent::Wheel ||
           type==QEvent::WindowDeactivate)
            hide();
        if(type==QEvent::MouseMove &&
           geometry().adjusted(-clearance,-clearance,clearance,clearance/2).contains(static_cast<QMouseEvent*>(event)->globalPosition().toPoint()))
            hide();
    }
    return false;
}

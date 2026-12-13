#include "pet.h"
#include "launcher.h"
#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QEasingCurve>
#include <cmath>

QString actionName(QString id){
    if(id.startsWith("scene:"))return id.mid(6);
    static const QMap<QString,QString> names={{"capture","截图"},{"scenes","启动场景"},
        {"pin","贴图"},{"history","最近截图"},{"settings","工具箱"},{"hide","隐藏桌宠"}};
    return names.value(id,id);
}
QStringList actions(const Profile &profile){
    QStringList ids={"capture","scenes","pin","history","settings","hide"};
    for(auto &s:profile.scenes)ids<<"scene:"+s.name;
    return ids;
}
QPoint keepVisible(QPoint pos,QSize size){
    auto s=QGuiApplication::screenAt(pos+QPoint(size.width()/2,size.height()/2));
    if(!s)s=QGuiApplication::primaryScreen();
    QRect r=s->availableGeometry();
    return {qBound(r.left(),pos.x(),qMax(r.left(),r.right()-size.width()+1)),
            qBound(r.top(),pos.y(),qMax(r.top(),r.bottom()-size.height()+1))};
}

namespace {
void drawCat(QPainter &p,double phase,bool blink,bool asleep,QString mood){
    p.setRenderHint(QPainter::Antialiasing);
    const QColor dark("#472e34"),cream("#fff5e4"),orange("#ffac60"),blush("#ff9690");
    QPen outline(dark,3.3,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);
    auto oval=[&](double x,double y,double w,double h,QColor fill,bool border=true){
        p.setPen(border?outline:QPen(Qt::NoPen));p.setBrush(fill);p.drawEllipse(QRectF(x,y,w,h));
    };
    auto shape=[&](QPainterPath path,QColor fill,bool border=true){
        p.setPen(border?outline:QPen(Qt::NoPen));p.setBrush(fill);p.drawPath(path);
    };
    oval(16,108,100,12,QColor(45,24,31,50),false);
    p.save();
    p.translate(86,101); p.rotate(9*std::sin(phase));
    QPainterPath tail;tail.moveTo(0,8);tail.cubicTo(32,18,42,-17,24,-25);
    tail.cubicTo(8,-32,24,-2,0,-5);tail.closeSubpath();shape(tail,orange);
    p.restore();
    oval(30,66,67,47,cream);
    oval(29,98,29,16,cream);oval(72,98,26,16,cream);
    p.save();
    p.translate(0,(asleep?7:0)+1.6*std::sin(phase));
    QPainterPath head;
    head.moveTo(16,50);head.cubicTo(14,30,18,10,25,10);head.quadTo(32,9,47,26);
    head.quadTo(64,22,78,26);head.quadTo(97,8,103,11);head.quadTo(110,14,110,50);
    head.cubicTo(126,88,87,90,64,90);head.cubicTo(26,90,-1,85,16,50);
    shape(head,cream);
    p.save();p.setClipPath(head);
    oval(4,-5,53,55,orange,false);oval(74,-3,45,55,orange,false);
    p.restore();shape(head,Qt::transparent);
    for(int side:{0,1}){
        p.save();if(side){p.translate(126,0);p.scale(-1,1);}
        QPainterPath ear;ear.moveTo(23,37);ear.lineTo(26,20);ear.lineTo(39,32);ear.closeSubpath();shape(ear,blush,false);
        oval(23,66,16,8,blush,false);
        if(blink||asleep||mood=="开心"){
            p.setPen(QPen(dark,3.4,Qt::SolidLine,Qt::RoundCap));p.setBrush(Qt::NoBrush);
            QPainterPath eye;eye.moveTo(33,59);eye.quadTo(39,mood=="开心"?49:66,45,59);p.drawPath(eye);
        }else{
            oval(34,50,12,16,dark,false);oval(36,52,5,5,Qt::white,false);
        }
        p.setPen(QPen(dark,2,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(7,62,20,65);p.drawLine(8,74,20,71);p.restore();
    }
    oval(59,61,8,5,dark,false);
    QPainterPath mouth;mouth.moveTo(54,68);mouth.quadTo(59,74,63,66);mouth.quadTo(67,74,72,68);
    p.setPen(QPen(dark,2.5,Qt::SolidLine,Qt::RoundCap));p.setBrush(Qt::NoBrush);p.drawPath(mouth);
    p.setPen(outline);p.setBrush(QColor("#55cfaa"));p.drawRoundedRect(QRectF(34,84,59,12),6,6);
    oval(56,89,15,15,QColor("#ffd466"));p.setPen(QPen(dark,2));p.drawLine(63,97,63,102);
    p.restore();
    if(mood=="拍照"){
        p.setPen(outline);p.setBrush(QColor("#46768a"));p.drawRoundedRect(QRectF(40,78,46,30),6,6);
        oval(53,82,21,21,cream);oval(58,87,11,11,dark,false);
    }
    if(asleep){
        // Keep both marks in the cat's 128-unit canvas, independent of font DPI.
        // Leave space for the left ear even at the top of the breathing cycle.
        auto sleepMark=[&](qreal x,qreal y,qreal size,qreal weight){
            p.setPen(QPen(dark,weight,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            const QPointF corners[]={{x,y},{x+size,y},{x,y+size},{x+size,y+size}};
            p.drawPolyline(corners,4);
        };
        sleepMark(5,18.5,5.8,2.2);
        sleepMark(13,4.5,7.6,2.5);
    }else if(!mood.isEmpty()){
        p.setPen(QPen(dark,3));p.setFont(QFont("Segoe UI",14,QFont::Bold));
        p.drawText(QPoint(7,19),"✦");
    }
}
QIcon glyph(QString id){
    static const QMap<QString,int> codes={{"capture",0xe722},{"scenes",0xe768},{"pin",0xe718},
        {"settings",0xe713},{"history",0xe81c},{"hide",0xed1a}};
    QPixmap icon(44,44);icon.fill(Qt::transparent);QPainter p(&icon);
    QFont font("Segoe MDL2 Assets");font.setPixelSize(34);
    p.setFont(font);p.setPen(QColor("#126957"));p.drawText(icon.rect(),Qt::AlignCenter,QString(QChar(codes.value(id,0xe768))));
    return QIcon(icon);
}
}

QPixmap catPortrait(int size){
    QPixmap pix(size,size);pix.fill(Qt::transparent);QPainter p(&pix);
    p.scale(size/128.,size/128.);drawCat(p,0,false,false,{});return pix;
}

Pet::Pet():QWidget(nullptr,Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint|Qt::Tool),
           // A native popup shadow outlines the entire transparent rectangle.
           menu(nullptr,Qt::Popup|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint|Qt::NoDropShadowWindowHint){
    setAttribute(Qt::WA_TranslucentBackground);setAttribute(Qt::WA_ShowWithoutActivating);
    menu.setAttribute(Qt::WA_TranslucentBackground);
    menu.installEventFilter(this);
    setWindowTitle("糯米桌宠");int extent=qBound(124,QGuiApplication::primaryScreen()->geometry().width()/18,196);
    setFixedSize(extent,extent);
    setCursor(Qt::PointingHandCursor);
    menu.setStyleSheet("QToolButton{background:#fffdf5;color:#183b35;border:1px solid #b9dace;"
                       "border-radius:22px;font: bold 12px 'Microsoft YaHei UI'}"
                       "QToolButton:hover{background:#bcf1d8;border-color:#4eab94}");
    idle.start();phase.start();
    connect(&animation,&QTimer::timeout,this,&Pet::tick);animation.start(165);
    connect(&edgeTimer,&QTimer::timeout,this,&Pet::advanceEdge);
    auto refresh=[this]{
        if(!dragging && !holding)restorePosition(pos(),edge);
    };
    auto watch=[this,refresh](QScreen *s){
        connect(s,&QScreen::availableGeometryChanged,this,refresh,Qt::QueuedConnection);
        connect(s,&QScreen::geometryChanged,this,refresh,Qt::QueuedConnection);
    };
    for(auto s:qApp->screens())watch(s);
    connect(qApp,&QGuiApplication::screenAdded,this,[watch,refresh](QScreen *s){watch(s);refresh();});
    connect(qApp,&QGuiApplication::screenRemoved,this,refresh,Qt::QueuedConnection);
}
void Pet::apply(const Profile &p){
    prefs=p;menu.hide();custom={};
    if(localPath(p.skin))custom.load(p.skin);
    if(!custom.isNull()){
        custom=custom.scaled(size(),Qt::KeepAspectRatio,Qt::SmoothTransformation);
        auto image=custom.toImage();
        skinBounds={};
        for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x)
            if(image.pixelColor(x,y).alpha()>32)skinBounds|=QRect(x,y,1,1);
        if(skinBounds.isEmpty())custom={};
        else skinBounds.translate((width()-custom.width())/2,(height()-custom.height())/2);
    }
    qDeleteAll(menu.findChildren<QToolButton*>());
    QStringList keys;
    for(auto &key:p.ring)if(::actions(p).contains(key) && !keys.contains(key) && keys.size()<8)keys<<key;
    if(keys.isEmpty())keys<<"settings";
    double scale=width()/124.;
    // Diagonal buttons need room for the full square hit target in the center.
    const bool axial=keys.size()<=2 || keys.size()==4;
    int radius=qRound((axial?110:keys.size()>6?139:125)*scale);
    int mid=radius+qRound(52*scale);
    int bw=qRound(86*scale),bh=qRound(66*scale);
    menu.setFixedSize(2*mid,2*mid);
    for(int i=0;i<keys.size();++i){
        auto key=keys[i];
        auto b=new QToolButton(&menu);b->setObjectName(key);
        b->installEventFilter(this);
        b->setIcon(glyph(key));b->setIconSize(QSize(22,22)*scale);
        b->setStyleSheet(QString("font:bold %1px 'Microsoft YaHei UI';border-radius:%2px;").arg(qRound(12*scale)).arg(qRound(22*scale)));
        b->ensurePolished();
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setToolTip(actionName(key));b->setCursor(Qt::PointingHandCursor);
        b->setText(b->fontMetrics().elidedText(actionName(key),Qt::ElideRight,bw-8));
        double a=2*M_PI*i/keys.size();
        b->setGeometry(mid+qRound(radius*std::sin(a))-bw/2,mid-qRound(radius*std::cos(a))-bh/2,bw,bh);
        connect(b,&QToolButton::clicked,this,[this,key]{menu.hide();if(action)action(key);});
    }
    center=new QToolButton(&menu);
    center->installEventFilter(this);
    center->setStyleSheet("background:transparent;border:0");
    center->setGeometry(mid-width()/2,mid-height()/2,width(),height());
    connect(center,&QToolButton::clicked,this,[this]{
        menu.hide();
        if(phase.elapsed()-pressedAt<QApplication::doubleClickInterval() && action)action(prefs.doubleClick);
    });
    if(!edge.isNull())dock(prefs.autoDock?edge:QPoint{},false);
    update();
}
void Pet::openRing(){
    menu.move(keepVisible(frameGeometry().center()-menu.rect().center(),menu.size()));
    menu.show();menu.raise();
}

QPoint dockingSide(QRect pet,QRect work,QRect display,const QList<QRect> &screens){
    int best=25;
    QPoint normal;
    auto consider=[&](int gap,QPoint n){
        if(gap<0 || gap>=best)return;
        // Check the strip beyond the physical display, including partially shared edges.
        QRect beyond=n.x()?QRect(n.x()<0?display.left()-1:display.right()+1,pet.top(),1,pet.height())
                          :QRect(pet.left(),n.y()<0?display.top()-1:display.bottom()+1,pet.width(),1);
        for(auto monitor:screens)if(monitor.intersects(beyond))return;
        best=gap;normal=n;
    };
    consider(pet.left()-work.left(),{-1,0});
    consider(work.right()-pet.right(),{1,0});
    consider(pet.top()-work.top(),{0,-1});
    consider(work.bottom()-pet.bottom(),{0,1});
    return normal;
}
namespace {
constexpr double tucked=.15,peek=.60;
QPoint nearEdge(QRect pet){
    auto display=QGuiApplication::screenAt(pet.center());
    if(!display)return {};
    QList<QRect> screens;
    for(auto s:QGuiApplication::screens())screens<<s->geometry();
    return dockingSide(pet,display->availableGeometry(),display->geometry(),screens);
}
}

// Keep the native window on the work area. Only the visible strip receives input.
// The artwork slides behind the edge, never onto a taskbar or another monitor.
void Pet::dock(QPoint normal,bool animate){
    edge=normal;
    away.invalidate();transition.invalidate();
    edgeTimer.stop();exposure=target=1;
    auto display=QGuiApplication::screenAt(geometry().center());
    if(edge.isNull() || !display){edge={};clearMask();update();return;}
    const auto work=display->availableGeometry();
    auto anchor=pos();
    if(edge.x())anchor.setX(edge.x()<0?work.left():work.right()-width()+1);
    if(edge.y())anchor.setY(edge.y()<0?work.top():work.bottom()-height()+1);
    if(nearEdge(QRect(anchor,size()))!=edge){edge={};clearMask();update();return;}
    move(anchor);
    waitForExit=geometry().adjusted(-12,-12,12,12).contains(QCursor::pos());
    if(animate)reveal(tucked);
    else{exposure=target=tucked;updateClip();edgeTimer.start(60);}
}
void Pet::restorePosition(QPoint position,QPoint normal){
    menu.hide();
    holding=dragging=false;idle.restart();
    auto display=QGuiApplication::screenAt(position+rect().center());
    if(!display || position.x()==-32000){
        auto work=QGuiApplication::primaryScreen()->availableGeometry();
        position=work.bottomRight()-QPoint(width()*2,height()*2);
        normal={};
    }
    move(keepVisible(position,size()));
    dock(prefs.autoDock?normal:QPoint{},false);
}
void Pet::reveal(double amount){
    if(target==amount)return;
    from=exposure;target=amount;transition.start();
    edgeTimer.start(16);
}
QPoint Pet::offset()const{
    if(edge.isNull())return {};
    // The bundled cat turns its ears towards the desktop. Custom skins keep their orientation.
    int distance=qRound(width()*.93);
    if(!custom.isNull()){
        if(edge.x()<0)distance=skinBounds.right()+1;
        if(edge.x()>0)distance=width()-skinBounds.left();
        if(edge.y()<0)distance=skinBounds.bottom()+1;
        if(edge.y()>0)distance=height()-skinBounds.top();
    }
    const int depth=custom.isNull()?qRound(width()*.87):(edge.x()?skinBounds.width():skinBounds.height());
    const auto travel=distance-qMax(12,qRound(depth*exposure));
    return edge*qMax(0,qRound(travel*qMin(1.,(1-exposure)/.22)));
}
void Pet::updateClip(){
    const auto strip=rect().intersected(rect().translated(offset()));
    if(strip==rect())clearMask();else setMask(QRegion(strip));
    update();
}
void Pet::advanceEdge(){
    if(!isVisible() || menuVisible() || holding || dragging)return;
    if(transition.isValid()){
        double t=qMin(1.,transition.elapsed()/300.);
        auto easing=target==peek?QEasingCurve::OutBack:QEasingCurve::InOutCubic;
        exposure=from+(target-from)*QEasingCurve(easing).valueForProgress(t);
        if(t>=1){exposure=target;transition.invalidate();edgeTimer.start(60);}
        updateClip();
    }
    QRect zone=rect().intersected(rect().translated(offset())).translated(pos());
    const bool nearby=zone.adjusted(-12,-12,12,12).contains(QCursor::pos());
    if(!nearby)waitForExit=false;
    if(nearby && !waitForExit && prefs.peekOnHover){
        away.invalidate();
        if(!transition.isValid() || target==peek)reveal(peek);
    }else if(target==peek){
        if(!away.isValid())away.start();
        if(away.elapsed()>=600)reveal(tucked);
    }
}
bool Pet::eventFilter(QObject *watched,QEvent *e){
    if(watched==center && e->type()==QEvent::Paint){
        QPainter painter(center);
        drawPet(painter);
        return true;
    }
    if(watched==&menu && (e->type()==QEvent::Show || e->type()==QEvent::Hide)){
        if(e->type()==QEvent::Hide && !edge.isNull()){
            waitForExit=true;reveal(tucked);
        }
        update();
    }
    // A popup at the edge moves inwards. The second press is still at the original cat.
    if(menu.isVisible() && (e->type()==QEvent::MouseButtonPress || e->type()==QEvent::MouseButtonDblClick)){
        auto mouse=static_cast<QMouseEvent*>(e);
        if(mouse->button()==Qt::LeftButton && phase.elapsed()-pressedAt<QApplication::doubleClickInterval()
           && (mouse->globalPosition().toPoint()-pressed).manhattanLength()<QApplication::startDragDistance()){
            pressedAt=-999;menu.hide();
            if(action)action(prefs.doubleClick);
            return true;
        }
    }
    return QWidget::eventFilter(watched,e);
}
void Pet::toggleMenu(){if(menu.isVisible())menu.hide();else openRing();}
void Pet::react(QString mood){feedback=mood;until=phase.elapsed()+1700;idle.restart();update();}
void Pet::tick(){
    if(!isVisible()||dragging)return;
    animation.setInterval(idle.elapsed()>60000?950:(prefs.energy?240:360));
    if(phase.elapsed()>until)feedback.clear();
    if(menuVisible()){center->update();return;}
    if(!edge.isNull() || holding){update();return;}
    if(prefs.energy && idle.elapsed()>9000 && idle.elapsed()<60000){
        int duration=prefs.energy==2?7000:18000;
        if(idle.elapsed()%duration<1450){
            auto dest=pos()+QPoint(direction*(prefs.energy+1),0);
            if(keepVisible(dest,size())!=dest)direction*=-1;
            else move(dest);
        }
    }
    update();
}
void Pet::paintEvent(QPaintEvent*){
    QPainter p(this);
    if(menu.isVisible()){
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(rect(),Qt::transparent);
        return;
    }
    if(!edge.isNull()){
        p.translate(offset());
        if(custom.isNull()){
            const double angle=edge.x()?-90*edge.x():(edge.y()<0?180:0);
            const double tilt=qBound(0.,(exposure-tucked)/(peek-tucked),1.);
            const double turn=(angle+8*tilt*(edge.x()<0?-1:1))*qMin(1.,(1-exposure)/.4);
            // Leave room for ears and paws as the square canvas turns through a diagonal.
            const double fit=1-.19*std::pow(std::sin(turn*M_PI/90.),2);
            p.translate(width()/2.,height()/2.);
            p.rotate(turn);p.scale(fit,fit);
            p.translate(-width()/2.,-height()/2.);
        }
    }
    drawPet(p);
}
void Pet::drawPet(QPainter &p){
    double t=phase.elapsed()/560.;
    if(!custom.isNull()){
        p.drawPixmap((width()-custom.width())/2,(height()-custom.height())/2+qRound(1.5*std::sin(t)),custom);return;
    }
    p.scale(width()/128.,height()/128.);
    const bool docked=!edge.isNull() && !menuVisible();
    if(!docked && prefs.energy && idle.elapsed()%26000>24900){p.translate(0,9);p.scale(1,0.92);}
    drawCat(p,t,phase.elapsed()%4240<170,!docked && idle.elapsed()>60000,feedback);
}
void Pet::mousePressEvent(QMouseEvent *e){
    if(e->button()!=Qt::LeftButton)return;
    animation.setInterval(165);idle.restart();dragging=false;suppress=false;pressedAt=phase.elapsed();
    holding=true;pressed=e->globalPosition().toPoint();delta=pressed-pos();
}
void Pet::mouseMoveEvent(QMouseEvent *e){
    if(!(e->buttons()&Qt::LeftButton))return;
    auto g=e->globalPosition().toPoint();
    if((g-pressed).manhattanLength()>QApplication::startDragDistance())dragging=true;
    if(dragging){
        if(!edge.isNull())dock({},false);
        move(keepVisible(g-delta,size()));
    }
}
void Pet::mouseReleaseEvent(QMouseEvent *e){
    if(e->button()==Qt::RightButton){if(action)action("manage");return;}
    if(e->button()!=Qt::LeftButton)return;
    holding=false;
    if(dragging){
        dragging=false;
        if(prefs.autoDock)dock(nearEdge(geometry()),true);
        if(moved)moved(pos());
    }
    else if(!suppress)openRing();
    suppress=false;
}
void Pet::mouseDoubleClickEvent(QMouseEvent *e){
    if(e->button()==Qt::LeftButton){suppress=true;menu.hide();if(action)action(prefs.doubleClick);}
}

#include "capture.h"
#include "regions.h"
#include "output.h"
#include <QApplication>
#include <QScreen>
#include <QPainter>
#include <QMouseEvent>
#include <QInputDialog>
#include <QSpinBox>
#include <windows.h>
#include <dwmapi.h>

using namespace Visnip;

QRect desktopRect(){
    return {GetSystemMetrics(SM_XVIRTUALSCREEN),GetSystemMetrics(SM_YVIRTUALSCREEN),
        GetSystemMetrics(SM_CXVIRTUALSCREEN),GetSystemMetrics(SM_CYVIRTUALSCREEN)};
}

// Use physical pixels, including displays left of the primary screen.
QImage grabPixels(QRect area){
    if(area.isEmpty()) return {};
    HDC screen=GetDC(nullptr);
    if(!screen) return {};
    HDC memory=CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=area.width();
    info.bmiHeader.biHeight=-area.height();
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    void *bits=nullptr;
    HBITMAP bitmap=CreateDIBSection(screen,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    QImage image;
    if(memory && bitmap && bits){
        auto old=SelectObject(memory,bitmap);
        if(BitBlt(memory,0,0,area.width(),area.height(),screen,area.x(),area.y(),SRCCOPY|CAPTUREBLT)){
            GdiFlush();
            image=QImage(static_cast<uchar*>(bits),area.width(),area.height(),QImage::Format_RGB32).copy();
        }
        SelectObject(memory,old);
    }
    if(bitmap) DeleteObject(bitmap);
    if(memory) DeleteDC(memory);
    ReleaseDC(nullptr,screen);
    return image;
}

void Capture::stopInspection(){
    inspection.stop();
    if(query)query->cancel=true;
    query.reset();
}
void Capture::inspectControls(){
    if(!target.id || !isVisible() || !selection.isEmpty() || manual)return;
    if(!query)query=Smart::inspect(target,probe+origin);
    if(!query->ready){inspection.start(12);return;}
    auto preferred=hovered;
    Smart::combine(levels,preferred,query->controls,origin,pointer);
    if(!chosenLevel && preferred!=hovered && hovered.contains(preferred)){
        hovered=preferred;
        update();
    }
    query.reset();
}

Capture::Capture():QWidget(nullptr,Qt::Tool|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint){
    inspection.setSingleShot(true);
    connect(&inspection,&QTimer::timeout,this,&Capture::inspectControls);
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);
    buildBar();
}

void Capture::begin(QImage image,QPoint topLeft,QRect initial){
    origin=topLeft;
    background=std::move(image);
    selection=initial.intersected(background.rect());
    locked=!selection.isEmpty();
    stopInspection();windows.clear();
    if(!locked && smartSelect && QGuiApplication::platformName()=="windows")windows=Smart::windows(winId());
    levels.clear();manual=chosenLevel=false;wheelDelta=0;
    hovered={}; drawing=selecting=adjusting=false;
    bar->hide();changeTool(-1);
    for(QString key:{"长图","重选"}) bar->findChild<QToolButton*>(key)->setEnabled(!locked);
    setGeometry(QRect(origin,background.size()));
    show();raise();activateWindow();setFocus();
    if(locked) edit();else recommend(QCursor::pos()-origin);
    update();
}
void Capture::changeTool(int id){
    tool=id;
    const bool mosaic=tool==int(AnnotationType::Mosaic);
    auto *size=stylePanel->findChild<QSpinBox*>();
    size->setToolTip(mosaic?"马赛克笔刷大小":"线宽 / 字号倍率");
    size->setAccessibleName(mosaic?"笔刷大小":"线宽");
    for(QString action:{"减小","增大"}){
        auto *b=stylePanel->findChild<QToolButton*>(action+"线宽");
        const auto label=action+(mosaic?"笔刷":"线宽");
        b->setToolTip(label);b->setAccessibleName(label);
    }
    for(auto *b:bar->findChildren<QToolButton*>())
        if(b->isCheckable())b->setChecked(b->property("tool").toInt()==tool);
    if(tool<0)stylePanel->hide();
    else if(bar->isVisible())placeBar();
    updateToolCursor();
    update();
    setFocus();
}
void Capture::updateToolCursor(){
    if(tool!=int(AnnotationType::Mosaic)){setCursor(Qt::CrossCursor);return;}
    const int d=Mosaic::diameter(widthPx);
    QPixmap ring(d+6,d+6);
    ring.fill(Qt::transparent);
    QPainter p(&ring);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF circle(3,3,d,d);
    p.setPen(QPen(QColor("#15372e"),3));
    p.drawEllipse(circle);
    p.setPen(QPen(Qt::white,1.5));
    p.drawEllipse(circle);
    p.end();
    setCursor(QCursor(ring));
}
void Capture::edit(){
    editor=Editor(background.copy(selection));
    refresh();
    placeBar();
}
void Capture::refresh(){
    updateHistoryButtons();
    edited=editor.result();update();
}
void Capture::updateHistoryButtons(){
    undoButton->setEnabled(editor.canUndo());
    redoButton->setEnabled(editor.canRedo());
}
void Capture::placeBar(){
    QRect bounds=rect();
    auto *s=QGuiApplication::screenAt(selection.center()+origin);
    if(s)bounds=s->geometry().translated(-origin).intersected(rect());
    const qreal scale=s?qBound(1.,s->logicalDotsPerInch()/96.,1.5):1.;
    layoutBar(bounds.width(),scale);
    const int gap=qRound(12*scale),spacing=gap/2;
    const int total=bar->height()+spacing+stylePanel->height();
    const int below=bounds.bottom()-selection.bottom()-gap;
    const int above=selection.top()-bounds.top()-gap;
    // Choose the side before the first click so the main buttons stay put.
    const bool up=below<total && above>below;
    int y=up?selection.top()-gap-bar->height():selection.bottom()+gap+1;
    if(qMax(above,below)<bar->height())y=selection.bottom()-bar->height()-4;
    auto clampX=[&](int x,int width){
        return qBound(bounds.left(),x,qMax(bounds.left(),bounds.right()-width+1));
    };
    bar->move(clampX(selection.right()-bar->width()+1,bar->width()),
              qBound(bounds.top(),y,qMax(bounds.top(),bounds.bottom()-bar->height()+1)));
    bar->show();
    if(tool<0)return;
    int center=bar->x();
    for(auto *b:bar->findChildren<QToolButton*>())
        if(b->isChecked())center=bar->x()+b->geometry().center().x();
    const int top=bar->y()-spacing-stylePanel->height();
    const int bottom=bar->geometry().bottom()+1+spacing;
    const bool fitsBelow=bottom+stylePanel->height()<=bounds.bottom()+1;
    const int panelY=(up && top>=bounds.top()) || !fitsBelow?top:bottom;
    const int panelX=qBound(bar->x(),center-stylePanel->width()/2,
                            qMax(bar->x(),bar->geometry().right()+1-stylePanel->width()));
    stylePanel->move(clampX(panelX,stylePanel->width()),
                     qMax(bounds.top(),panelY));
    stylePanel->show();
}
void Capture::finish(QString op){
    if(op!="cancel" && (selection.isEmpty() || selecting || adjusting)) return;
    auto area=selection.translated(origin);
    auto image=op=="cancel"?QImage{}:edited;
    stopInspection();windows.clear();levels.clear();
    hide();bar->hide();stylePanel->hide();
    background={}; edited={};editor=Editor();selection={};drawing=false;mosaicPen={};
    if(onDone)onDone(op,image,area);
}
void Capture::closeEvent(QCloseEvent *e){
    if(!background.isNull())finish("cancel");
    e->accept();
}
void Capture::paintEvent(QPaintEvent*){
    QPainter p(this);
    p.drawImage(0,0,background);
    QRect box=selection.isEmpty()?hovered:selection;
    p.setClipRegion(QRegion(rect())-QRegion(box));
    p.fillRect(rect(),QColor(5,22,21,120));
    p.setClipping(false);
    if(box.isEmpty()){paintLens(p,{});return;}
    if(!selection.isEmpty() && !selecting && !adjusting){
        if(drawing && stroke.type!=AnnotationType::Mosaic && stroke.isValid()){
            auto preview=edited;
            renderAnnotationItemToImage(preview,edited,stroke);
            p.drawImage(box.topLeft(),preview);
        }else p.drawImage(box.topLeft(),edited);
    }
    const auto *display=QGuiApplication::screenAt(box.center()+origin);
    const qreal scale=display?qBound(1.,display->logicalDotsPerInch()/96.,1.5):1.;
    const QColor mint("#16c590");
    p.setPen(QPen(mint,qRound(2*scale)));
    p.drawRect(QRectF(box).adjusted(-1,-1,1,1));
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    if(!selection.isEmpty() && !locked && tool<0 && editor.canReframe() && !selecting){
        p.setBrush(mint);
        int r=qRound(3.5*scale);
        for(int x:{box.left(),box.center().x(),box.right()})
            for(int y:{box.top(),box.center().y(),box.bottom()})
                if(x!=box.center().x() || y!=box.center().y())
                    p.drawRoundedRect(QRectF(x-r,y-r,r*2+1,r*2+1),2,2);
    }
    QFont font=p.font();font.setPixelSize(qRound(14*scale));p.setFont(font);
    QString label=QString("%1 × %2").arg(box.width()).arg(box.height());
    QRect tip(0,0,p.fontMetrics().horizontalAdvance(label)+20,p.fontMetrics().height()+8);
    const QRect bounds=display?display->geometry().translated(-origin).intersected(rect()):rect();
    tip.moveLeft(qBound(bounds.left(),box.left(),qMax(bounds.left(),bounds.right()+1-tip.width())));
    tip.moveTop(box.top()-tip.height()-10);
    auto tools=bar->isVisible()?bar->geometry():QRect{};
    if(stylePanel->isVisible())tools=tools.united(stylePanel->geometry());
    if(tip.intersects(tools))tip.moveBottom(tools.top()-8);
    if(!bounds.contains(tip)){
        tip.moveTop(box.bottom()+10);
        if(tip.intersects(tools))tip.moveTop(tools.bottom()+8);
    }
    if(!bounds.contains(tip))
        tip.moveTop(qBound(bounds.top(),box.top()+8,qMax(bounds.top(),bounds.bottom()+1-tip.height())));
    p.setBrush(QColor(17,53,47,220));p.drawRoundedRect(tip,7,7);p.setPen(Qt::white);
    p.drawText(tip,Qt::AlignCenter,label);
    paintLens(p,tip);
}
Qt::Edges Capture::hitEdges(QPoint p)const{
    Qt::Edges hit;
    if(!selection.adjusted(-5,-5,5,5).contains(p))return hit;
    if(qAbs(p.x()-selection.left())<=5)hit|=Qt::LeftEdge;
    else if(qAbs(p.x()-selection.right())<=5)hit|=Qt::RightEdge;
    if(qAbs(p.y()-selection.top())<=5)hit|=Qt::TopEdge;
    else if(qAbs(p.y()-selection.bottom())<=5)hit|=Qt::BottomEdge;
    return hit;
}
void Capture::reselect(QPoint point){
    selecting=adjusting=drawing=false;
    selection={};hovered={};edited={};editor=Editor();mosaicPen={};
    bar->hide();changeTool(-1);recommend(point);
}
void Capture::mousePressEvent(QMouseEvent *e){
    if(e->button()==Qt::RightButton){
        if(tool>=0){
            drawing=false;mosaicPen={};changeTool(-1);refresh();
        }else if(locked || selection.isEmpty())finish("cancel");
        else if(selecting || !editor.canUndo())reselect(e->pos());
        return;
    }
    if(e->button()!=Qt::LeftButton)return;
    setFocus();
    anchor=e->pos();
    if(selection.isEmpty()){
        if(e->modifiers().testFlag(Qt::ShiftModifier))hovered={};
        else if(pointer!=anchor)recommend(anchor);
        stopInspection();selecting=true;selection=QRect(anchor,anchor);update();return;
    }
    if(!locked && tool<0 && editor.canReframe()){
        edges=hitEdges(anchor);
        if(edges || selection.contains(anchor)){
            adjusting=true;beforeDrag=selection;bar->hide();
        }
        return;
    }
    if(!selection.contains(anchor)||tool<0)return;
    stroke=AnnotationItem{};
    stroke.type=static_cast<AnnotationType>(tool);
    stroke.style.stroke=stroke.style.text=ink;
    stroke.style.arrowHeadMode=arrowMode;
    stroke.style.strokeWidth=widthPx;stroke.style.fontSize=14+widthPx*3;
    stroke.style.fill=Qt::transparent;
    QPoint a=anchor-selection.topLeft();
    if(tool==4){
        bool ok=false;
        stroke.text=QInputDialog::getMultiLineText(this,"添加文字","文字内容",{},&ok);
        if(ok && !stroke.text.trimmed().isEmpty()){
            stroke.rect=QRect(a,edited.rect().bottomRight());
            editor.add(stroke);refresh();
        }
        setFocus();return;
    }
    stroke.points<<a; drawing=true;
    if(stroke.type==AnnotationType::Mosaic){
        stroke.style.mosaicPaintMode=MosaicPaintMode::Brush;
        stroke.style.mosaicBlock=6+widthPx;
        mosaicPen=Mosaic::pen(edited,stroke.style);
        track(anchor);
    }
}
void Capture::track(QPoint pos){
    if(selecting)pointer=pos;
    if(selecting) selection=QRect(anchor,pos).normalized().intersected(rect());
    else if(adjusting){
        auto delta=pos-anchor;
        selection=beforeDrag;
        if(!edges){
            selection.moveTo(qBound(0,beforeDrag.x()+delta.x(),width()-beforeDrag.width()),
                             qBound(0,beforeDrag.y()+delta.y(),height()-beforeDrag.height()));
        }
        if(edges&Qt::LeftEdge)selection.setLeft(qBound(0,beforeDrag.left()+delta.x(),beforeDrag.right()-2));
        if(edges&Qt::RightEdge)selection.setRight(qBound(beforeDrag.left()+2,beforeDrag.right()+delta.x(),width()-1));
        if(edges&Qt::TopEdge)selection.setTop(qBound(0,beforeDrag.top()+delta.y(),beforeDrag.bottom()-2));
        if(edges&Qt::BottomEdge)selection.setBottom(qBound(beforeDrag.top()+2,beforeDrag.bottom()+delta.y(),height()-1));
    }
    else if(drawing){
        QPoint a=anchor-selection.topLeft(), b=pos-selection.topLeft();
        if(stroke.type==AnnotationType::Mosaic){
            auto &points=stroke.points;
            if(points.size()>1 && points.last()==b)return;
            const auto previous=points.last().toPoint();
            points<<b;
            Mosaic::paint(edited,mosaicPen,points,points.size()-1);
            const int r=Mosaic::diameter(stroke.style.strokeWidth)/2+2;
            update(QRect(previous,b).normalized().adjusted(-r,-r,r,r).translated(selection.topLeft()).intersected(selection));
            return;
        }
        stroke.rect=QRect(a,b).normalized();
        if(tool==2)stroke.points={a,b};
        if(tool==3)stroke.points<<b;
    }
    update();
}
void Capture::recommend(QPoint point){
    pointer=point;
    if(!smartSelect || manual){stopInspection();hovered={};levels.clear();update();return;}
    Smart::Window next{};
    for(const auto &w:std::as_const(windows))if(w.bounds.contains(point+origin)){
        next=w;break;
    }
    const bool client=!next.id || next.client.contains(point+origin);
    const bool inside=!levels.isEmpty() && hovered.contains(point) && next.id==target.id &&
                      (!next.id || client==target.client.contains(probe+origin));
    if(inside && levels.first().contains(point) && (probe-point).manhattanLength()<(chosenLevel?16:5)){
        update();return;
    }
    // The window is a fallback, not a region that should trap the cursor.
    if(!inside || hovered==levels.last()){chosenLevel=false;wheelDelta=0;}
    probe=point;
    stopInspection();target=next;
    if(!rect().contains(point)){levels.clear();hovered={};update();return;}
    const QRect window=next.id?next.bounds.translated(-origin).intersected(rect()):rect();
    if(!client){
        levels={window};hovered=window;update();return;
    }
    if(next.id)inspection.start(45);
    auto candidates=Smart::regions(background,window,point);
    // Keep the confirmed bounds and their parents on the frozen image. Only
    // refine inwards while the pointer is inside, never flash the whole window
    // while waiting for UI Automation or crossing a low-contrast edge.
    if(inside && hovered!=window){
        levels=levels.mid(levels.indexOf(hovered));
        for(auto it=candidates.crbegin();it!=candidates.crend();++it)
            if(*it!=hovered && hovered.contains(*it))levels.prepend(*it);
    }else{
        levels=std::move(candidates);
        hovered=window;
    }
    if(chosenLevel){update();return;}
    for(const auto &box:std::as_const(levels)){
        if(box==hovered)break;
        // Icons, small buttons and single-line fields are opt-in via wheel down.
        if(box.width()>=72 && box.height()>=36 && (box.width()>=168 || box.height()>=60)){
            hovered=box;break;
        }
    }
    update();
}
void Capture::mouseMoveEvent(QMouseEvent *e){
    if(selecting || drawing || adjusting)track(e->pos());
    else if(selection.isEmpty()){
        recommend(e->pos());
    }else if(tool<0 && !locked && editor.canReframe()){
        auto hit=hitEdges(e->pos());
        bool h=hit&(Qt::LeftEdge|Qt::RightEdge),v=hit&(Qt::TopEdge|Qt::BottomEdge);
        if(h&&v)setCursor(hit.testFlag(Qt::LeftEdge)==hit.testFlag(Qt::TopEdge)?Qt::SizeFDiagCursor:Qt::SizeBDiagCursor);
        else setCursor(h?Qt::SizeHorCursor:v?Qt::SizeVerCursor:Qt::SizeAllCursor);
    }else if(tool!=int(AnnotationType::Mosaic))setCursor(Qt::CrossCursor);
}
void Capture::mouseReleaseEvent(QMouseEvent *e){
    if(e->button()!=Qt::LeftButton)return;
    if(selecting){
        track(e->pos());selecting=false;
        if((anchor-e->pos()).manhattanLength()<=3)
            selection=hovered;
        if(selection.width()>2 && selection.height()>2)edit();
        else {selection={};update();}
    }else if(adjusting){
        track(e->pos());adjusting=false;edit();
    }else if(drawing){
        track(e->pos());drawing=false;
        editor.add(stroke);
        if(stroke.type==AnnotationType::Mosaic){
            mosaicPen={};
            updateHistoryButtons();
        }else refresh();
    }
}
void Capture::mouseDoubleClickEvent(QMouseEvent *e){
    if(e->button()==Qt::LeftButton && tool<0 && selection.contains(e->pos()))finish("copy");
}
void Capture::wheelEvent(QWheelEvent *e){
    if(!selection.isEmpty() || manual || selecting)return;
    if(pointer!=e->position().toPoint())recommend(e->position().toPoint());
    if(levels.isEmpty())return;
    wheelDelta+=e->angleDelta().y();
    if(qAbs(wheelDelta)<120)return;
    const int index=levels.indexOf(hovered)+wheelDelta/120;
    wheelDelta%=120;
    hovered=levels[qBound(0,index,int(levels.size()-1))];
    chosenLevel=true;update();
}
void Capture::keyReleaseEvent(QKeyEvent *e){
    if(e->key()==Qt::Key_Shift && !e->isAutoRepeat()){
        manual=false;
        if(selection.isEmpty())recommend(pointer);
    }
}
void Capture::keyPressEvent(QKeyEvent *e){
    if(e->key()==Qt::Key_Shift && selection.isEmpty()){
        manual=true;recommend(pointer);return;
    }
    if(selection.isEmpty() && background.rect().contains(pointer)){
        if(e->matches(QKeySequence::Copy)){
            copyPrivate(background.pixelColor(pointer).name().toUpper());
            finish("cancel");return;
        }
        QPoint step;
        if(e->key()==Qt::Key_Left)step.setX(-1);
        if(e->key()==Qt::Key_Right)step.setX(1);
        if(e->key()==Qt::Key_Up)step.setY(-1);
        if(e->key()==Qt::Key_Down)step.setY(1);
        if(!step.isNull()){
            auto next=pointer+step;
            if(rect().contains(next)){
                QCursor::setPos(origin+next);
                recommend(next);
            }
            return;
        }
    }
    if(e->key()==Qt::Key_Escape)finish("cancel");
    else if(drawing)return;
    else if(e->matches(QKeySequence::Undo)){editor.undo();refresh();}
    else if(e->matches(QKeySequence::Redo)){editor.redo();refresh();}
    else if(e->matches(QKeySequence::Save))finish("save");
    else if(e->key()==Qt::Key_F3)finish("pin");
    else if(e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter || e->matches(QKeySequence::Copy))finish("copy");
}

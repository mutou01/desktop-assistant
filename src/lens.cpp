#include "capture.h"
#include <QScreen>
#include <QGuiApplication>
#include <QPainterPath>

void Capture::paintLens(QPainter &p,const QRect &label)const{
    if(!magnifier || !background.rect().contains(pointer) || (!selection.isEmpty() && !selecting))return;
    const QPoint global=pointer+origin;
    auto screen=QGuiApplication::screenAt(global);
    QRect bounds=screen?screen->geometry().translated(-origin).intersected(rect()):rect();
    if(!bounds.contains(pointer))bounds=rect();
    const qreal scale=screen?qBound(1.,screen->logicalDotsPerInch()/96.,1.6):1.;
    QFont font=p.font();font.setPixelSize(qRound(14*scale));
    p.save();p.setFont(font);
    const QString coord=QString("%1, %2").arg(global.x()).arg(global.y());
    const auto color=background.pixelColor(pointer);
    const QString hint="Ctrl+C  复制色值";
    const int pad=qRound(10*scale),row=p.fontMetrics().height()+pad/2;
    const int w=qMax(qRound(172*scale),qMax(p.fontMetrics().horizontalAdvance(coord)+pad*6,
        p.fontMetrics().horizontalAdvance(hint)+pad*2));
    const int h=qRound(112*scale),gap=qRound(23*scale);
    const QSize size(w,h+pad*2+row*(selecting?2:3));
    QRect panel;
    const QRect shield(pointer-QPoint(gap-1,gap-1),QSize(2*gap-1,2*gap-1));
    const auto box=selecting?selection:hovered;
    QList<QPoint> positions;
    for(int dx:{gap,-gap-w})for(int dy:{gap,-gap-size.height()})positions<<pointer+QPoint(dx,dy);
    if(!box.isEmpty()){
        positions<<QPoint(pointer.x()+gap,box.bottom()+pad)<<QPoint(pointer.x()+gap,box.top()-size.height()-pad)
                 <<QPoint(box.right()+pad,pointer.y()+gap)<<QPoint(box.left()-w-pad,pointer.y()+gap);
    }
    int best=INT_MAX;
    for(QPoint position:positions){
        QRect candidate(position,size);
        candidate.moveLeft(qBound(bounds.left()+4,candidate.x(),qMax(bounds.left()+4,bounds.right()-w-3)));
        candidate.moveTop(qBound(bounds.top()+4,candidate.y(),qMax(bounds.top()+4,bounds.bottom()-size.height()-3)));
        if(!bounds.contains(candidate) || shield.intersects(candidate) ||
           label.intersects(candidate.adjusted(-5,-5,5,5)))continue;
        const auto overlap=candidate.intersected(box);
        const auto distance=(pointer-candidate.center()).manhattanLength();
        const int cost=distance+overlap.width()*overlap.height()/40;
        if(cost<best){panel=candidate;best=cost;}
    }
    if(panel.isEmpty()){p.restore();return;}
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(QColor(10,34,31,36));p.setPen(Qt::NoPen);
    p.drawRoundedRect(panel.adjusted(-2,-1,2,4),pad,pad);
    QPainterPath mask;mask.addRoundedRect(panel,pad,pad);
    p.fillPath(mask,QColor("#f9fcfa"));p.setClipPath(mask);
    const QRect preview(panel.topLeft(),QSize(w,h));
    p.fillRect(preview,QColor("#dce6e3"));
    const int zoom=qRound(9*scale);
    const QPoint center=preview.center();
    const QRect source=QRect(pointer-QPoint(14,9),QSize(29,19)).intersected(background.rect());
    p.save();p.setClipRect(preview,Qt::IntersectClip);
    p.setRenderHint(QPainter::SmoothPixmapTransform,false);
    p.drawImage(QRect(center+(source.topLeft()-pointer)*zoom-QPoint(zoom/2,zoom/2),source.size()*zoom),background,source);
    p.setRenderHint(QPainter::Antialiasing,false);
    const QColor mint("#16c590");
    const int line=qRound(2*scale);
    p.fillRect(preview.left(),center.y()-line/2,w,line,mint);
    p.fillRect(center.x()-line/2,preview.top(),line,h,mint);
    p.fillRect(QRect(center-QPoint(zoom/2,zoom/2),QSize(zoom,zoom)),color);
    p.setPen(QPen(mint,line));p.drawRect(QRect(center-QPoint(zoom/2,zoom/2),QSize(zoom,zoom)));
    p.restore();
    QRect text(panel.x()+pad,panel.y()+h+pad,w-pad*2,row);
    p.setPen(QColor("#173b35"));
    p.drawText(text,Qt::AlignVCenter|Qt::AlignLeft,"坐标");
    p.drawText(text,Qt::AlignVCenter|Qt::AlignRight,coord);
    text.translate(0,row);
    p.drawText(text,Qt::AlignVCenter|Qt::AlignLeft,"色值");
    const auto hex=color.name().toUpper();
    p.drawText(text,Qt::AlignVCenter|Qt::AlignRight,hex);
    p.setBrush(color);p.setPen(QColor("#b9ccc6"));
    p.drawRoundedRect(QRect(text.right()-p.fontMetrics().horizontalAdvance(hex)-2*pad,text.center().y()-pad/2,pad,pad),3,3);
    if(!selecting){
        text.translate(0,row);p.setPen(QColor("#49746c"));
        p.drawText(text,Qt::AlignVCenter|Qt::AlignLeft,hint);
    }
    p.setPen(QPen(QColor("#b9ccc6"),2));p.setBrush(Qt::NoBrush);p.drawPath(mask);
    p.restore();
}

#pragma once
#include <core/AnnotationModel.h>
#include <QPainter>
#include <QRandomGenerator>

namespace Mosaic {
inline int diameter(int width){return 12+6*width;}

// Freeze one pixel grid per stroke, so moving or doubling back never shifts the blocks.
inline QPen pen(QImage image,const Visnip::AnnotationStyle &style){
    Visnip::applyMosaic(image,image.rect(),style.mosaicBlock);
    return QPen(QBrush(image),diameter(style.strokeWidth),Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);
}

inline void paint(QImage &image,const QPen &pen,const QVector<QPointF> &points,int first=1){
    QPainter painter(&image);
    painter.setPen(pen);
    for(int i=first;i<points.size();++i){
        if(points[i-1]==points[i])painter.drawPoint(points[i]);
        else painter.drawLine(points[i-1],points[i]);
    }
}
}

class Editor {
    QImage source;
    Visnip::AnnotationDocument doc;
public:
    explicit Editor(QImage image={}):source(std::move(image)){}
    void add(const Visnip::AnnotationItem &item){ if(item.isValid()) doc.add(item); }
    bool undo(){return doc.undo();}
    bool redo(){return doc.redo();}
    bool canUndo()const{return doc.canUndo();}
    bool canRedo()const{return doc.canRedo();}
    bool canReframe()const{return !doc.canUndo() && !doc.canRedo();}
    QImage result()const{
        QImage out=source;
        for(auto &a:doc.items()){
            if(a.type==Visnip::AnnotationType::Mosaic && a.style.mosaicPaintMode==Visnip::MosaicPaintMode::Brush)
                Mosaic::paint(out,Mosaic::pen(out,a.style),a.points);
            else Visnip::renderAnnotationItemToImage(out,source,a);
        }
        return out;
    }
};

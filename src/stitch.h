#pragma once
#include <core/LongCaptureMatch.h>
#include <QPainter>

class ScrollPage {
    QImage doc;
    int frameHeight;
public:
    explicit ScrollPage(QImage first):doc(std::move(first)),frameHeight(doc.height()){}
    const QImage &image()const{return doc;}
    bool append(const QImage &frame){
        using namespace Visnip::LongCapture;
        if(frame.width()!=doc.width() || frame.height()!=frameHeight || frameHeight<60) return false;
        auto tail=doc.copy(0,doc.height()-frameHeight,doc.width(),frameHeight);
        if(tail==frame) return false;
        int minimum=qMax(36,frameHeight/4);
        auto m=matchSignatureInDocument(computeRowSignature(tail),0,computeRowSignature(frame),
                                        0,frameHeight-minimum,minimum);
        if(!m.valid || m.ambiguous || m.confidence<0.38 || m.score>5 || m.documentY<2) return false;
        int height=doc.height()+m.documentY;
        if(height>30000 || qint64(height)*doc.width()>48000000) return false;
        QImage next(doc.width(),height,doc.format());
        if(next.isNull()) return false;
        QPainter paint(&next);
        paint.drawImage(0,0,doc);
        paint.drawImage(0,doc.height(),frame,0,frameHeight-m.documentY,frame.width(),m.documentY);
        paint.end();
        doc=std::move(next);
        return true;
    }
};

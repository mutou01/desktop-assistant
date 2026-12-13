#pragma once
#include <QComboBox>
#include <QPainter>

// Keep native keyboard, popup and selection handling, but draw the chevron at the text scale.
class ToolboxCombo final:public QComboBox {
    void paintEvent(QPaintEvent *event) override{
        QComboBox::paintEvent(event);
        const double scale=font().pixelSize()/14.;
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(width()-14*scale,height()/2.);
        painter.scale(scale,scale);
        painter.setPen(QPen(QColor("#54736b"),1.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        painter.drawPolyline(QPolygonF{{-4,-2},{0,2},{4,-2}});
    }
};

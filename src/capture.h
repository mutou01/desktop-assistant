#pragma once
#include "editor.h"
#include "controls.h"
#include <QTimer>
#include <QWidget>
#include <QFrame>
#include <QToolButton>
#include <functional>

QImage grabPixels(QRect area);
QRect desktopRect();
class Capture : public QWidget {
    QImage background,edited;
    QRect selection,hovered;
    QList<QRect> levels;
    QList<Smart::Window> windows;
    Smart::Window target{};
    std::shared_ptr<Smart::Query> query;
    QTimer inspection;
    void inspectControls();
    void stopInspection();
    QPoint pointer,probe;
    int wheelDelta=0;
    bool manual=false,chosenLevel=false;
    void recommend(QPoint point);
    QRect beforeDrag;
    Qt::Edges edges;
    bool adjusting=false;
    Qt::Edges hitEdges(QPoint p)const;
    QPoint anchor,origin;
    QFrame *bar,*stylePanel,*styleDivider;
    QList<QWidget*> barItems,sizeItems,colorItems;
    void selectInk(QColor color);
    QToolButton *shape,*arrow,*undoButton,*redoButton;
    Visnip::ArrowHeadMode arrowMode=Visnip::ArrowHeadMode::SingleArrow;
    int shapeIndex=0;
    void buildBar();
    void layoutBar(int availableWidth,qreal scale);
    Editor editor;
    Visnip::AnnotationItem stroke;
    QPen mosaicPen;
    int tool=-1;
    bool selecting=false,drawing=false,locked=false;
    QColor ink={"#ff544e"};
    int widthPx=3;
    void reselect(QPoint point);
    void paintLens(QPainter &p,const QRect &label)const;
    void edit();
    void placeBar();
    void track(QPoint p);
    void finish(QString op);
    void changeTool(int id);
    void updateToolCursor();
    void refresh();
    void updateHistoryButtons();
public:
    Capture();
    bool smartSelect=true,magnifier=true;
    std::function<void(QString,QImage,QRect)> onDone;
    void begin(QImage image,QPoint topLeft, QRect initial={});
protected:
    void closeEvent(QCloseEvent*)override;
    void paintEvent(QPaintEvent*)override;
    void mousePressEvent(QMouseEvent*)override;
    void mouseMoveEvent(QMouseEvent*)override;
    void mouseReleaseEvent(QMouseEvent*)override;
    void mouseDoubleClickEvent(QMouseEvent*)override;
    void wheelEvent(QWheelEvent*)override;
    void keyReleaseEvent(QKeyEvent*)override;
    void keyPressEvent(QKeyEvent*)override;
};

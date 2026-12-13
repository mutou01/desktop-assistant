#pragma once
#include "profile.h"
#include <QWidget>
#include <QTimer>
#include <QToolButton>
#include <QElapsedTimer>
#include <functional>

QString actionName(QString id);
QStringList actions(const Profile &profile);
QPixmap catPortrait(int size=128);
QPoint keepVisible(QPoint position,QSize size);
QPoint dockingSide(QRect pet,QRect work,QRect display,const QList<QRect> &screens);
class Pet : public QWidget {
    QToolButton *center=nullptr;
    void drawPet(QPainter &p);
    QPoint edge;
    QTimer edgeTimer;
    QElapsedTimer transition,away;
    double exposure=1,from=1,target=1;
    bool holding=false,waitForExit=false;
    QRect skinBounds;
    void dock(QPoint normal,bool animate);
    void reveal(double amount);
    void advanceEdge();
    void updateClip();
    QPoint offset()const;
    Profile prefs;
    QWidget menu;
    QTimer animation;
    QElapsedTimer idle,phase;
    QPixmap custom;
    QPoint delta,pressed;
    bool dragging=false,suppress=false;
    int direction=1;
    QString feedback;
    qint64 until=0,pressedAt=-999;
    void openRing();
    void tick();
protected:
    bool eventFilter(QObject *watched,QEvent *event)override;
    void paintEvent(QPaintEvent*)override;
    void mousePressEvent(QMouseEvent*)override;
    void mouseReleaseEvent(QMouseEvent*)override;
    void mouseMoveEvent(QMouseEvent*)override;
    void mouseDoubleClickEvent(QMouseEvent*)override;
public:
    Pet();
    std::function<void(QString)> action;
    std::function<void(QPoint)> moved;
    void apply(const Profile &profile);
    void restorePosition(QPoint position,QPoint normal);
    QPoint dockEdge()const{return edge;}
    bool menuVisible()const{return menu.isVisible();}
    void closeMenu(){menu.hide();}
    QToolButton *ringButton(QString key){return menu.findChild<QToolButton*>(key);}
    void react(QString mood);
    void toggleMenu();
};

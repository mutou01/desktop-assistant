#pragma once
#include "stitch.h"
#include <QWidget>
#include <QTimer>
#include <functional>
#include <memory>

class QLabel;
class Pin:public QWidget {
    QImage image;
    QPoint delta;
public:
    std::function<void(const QImage&,bool)> save;
    explicit Pin(QImage image);
    void paintEvent(QPaintEvent*)override;
    void mousePressEvent(QMouseEvent*)override;
    void mouseMoveEvent(QMouseEvent*)override;
    void mouseDoubleClickEvent(QMouseEvent*)override;
    void wheelEvent(QWheelEvent*)override;
    void keyPressEvent(QKeyEvent*)override;
};
class LongPanel:public QWidget {
    std::unique_ptr<ScrollPage> page;
    QTimer poll;
    QRect area;
    QLabel *status;
    void finish(QString op);
public:
    LongPanel();
    std::function<void(QString,QImage,QRect)> done;
    void start(QImage first,QRect region);
    void frame(const QImage &image);
    void keyPressEvent(QKeyEvent*)override;
    void closeEvent(QCloseEvent*)override;
};

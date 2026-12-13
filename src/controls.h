#pragma once
#include <QRect>
#include <QList>
#include <atomic>
#include <memory>

namespace Smart {
struct Window {quintptr id; QRect bounds,client;};
struct Control {QRect bounds;bool secondary;bool primary;};
struct Query {
    std::atomic_bool ready=false,cancel=false;
    QList<Control> controls;
};
QList<Window> windows(quintptr exclude);
std::shared_ptr<Query> inspect(Window window,QPoint global);
void combine(QList<QRect> &levels,QRect &preferred,const QList<Control> &controls,QPoint origin,QPoint point);
}

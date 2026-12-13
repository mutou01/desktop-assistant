#pragma once
#include <QImage>
#include <QList>

namespace Smart {
// Coordinates are local to the frozen framebuffer. The last level is the window.
QList<QRect> regions(const QImage &frame,QRect window,QPoint point);
}

#pragma once
#include <QLabel>
#include <QPointer>
#include <QTimer>

class HoverTip final : public QLabel {
    QPointer<QWidget> owner;
    QTimer expiry;
    int clearance=0;
    void paintEvent(QPaintEvent *) override;
    bool eventFilter(QObject *object,QEvent *event) override;
    void present(QWidget *target,QPoint pos,const QString &message);
public:
    HoverTip();
};

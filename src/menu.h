#pragma once
#include <QMenu>
#include <QScreen>

// Capture uses physical pixels. Keep menu layout and glyph rendering in
// the same units, including the menus created by Qt's text editors.
inline void styleMenu(QMenu &menu,const QScreen *screen){
    if(!screen)screen=menu.screen();
    const auto scale=qBound(1.0,screen->logicalDotsPerInch()/96.0,1.5);
    const auto css=QString(
        "QMenu{font:%1px 'Microsoft YaHei UI';color:#213d39;background:#fcfdfb;"
        "border:1px solid #bdd5ca;padding:5px;}"
        "QMenu::item{padding:%2px %3px;border-radius:5px;}"
        "QMenu::item:selected{background:#d6ede2;color:#105341;}"
        "QMenu::item:disabled{color:#879994;}"
        "QMenu::separator{height:1px;background:#d7e4df;margin:4px 12px;}")
        .arg(qRound(15*scale)).arg(qRound(9*scale)).arg(qRound(18*scale));
    if(menu.styleSheet()==css)return;
    menu.setMinimumWidth(qRound(168*scale));
    menu.setStyleSheet(css);
}

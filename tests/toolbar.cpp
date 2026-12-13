#include "assistant.h"
#include <QHelpEvent>
#include <QLabel>
#include <QScreen>
#include <QSpinBox>
#include <QStyle>
#include <QStyleHints>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <dwmapi.h>
#include <cstdio>

#define REQUIRE(expr) do{if(!(expr)){std::printf("FAIL line %d: %s\n",__LINE__,#expr);return 1;}}while(false)

static QLabel *tipWindow(){
    for(auto *w:QApplication::topLevelWidgets())
        if(w->isVisible() && w->windowType()==Qt::ToolTip)return qobject_cast<QLabel*>(w);
    return nullptr;
}

static bool checkTip(QWidget *target,QPoint local,QString text,QString file,QWidget *avoid=nullptr){
    const QPoint pos=target->mapToGlobal(local);
    QHelpEvent help(QEvent::ToolTip,local,pos);
    QApplication::sendEvent(target,&help);
    // Inspect the synthetic hover in this event cycle, before a real cursor
    // move can dismiss the tip or replace it with another button's label.
    QApplication::processEvents();
    auto *tip=tipWindow();
    if(!tip || tip->text()!=text){
        qWarning()<<"Expected tooltip"<<text<<"got"<<(tip?tip->text():"<hidden>")<<"cursor"<<QCursor::pos();
        return false;
    }
    const auto g=tip->geometry();
    const auto screen=target->screen()->availableGeometry();
    auto shield=QRect(pos,QSize(1,1)).adjusted(-18,-18,32,32);
    std::printf("tip %s size=%dx%d font=%d clearance=%d\n",qPrintable(file),g.width(),g.height(),
                tip->fontMetrics().height(),!g.intersects(shield));
    DwmFlush();
    auto image=grabPixels(g);
    if(!image.save(file))return false;
    if(text=="文字"){
        const QRect region=g.united(QRect(target->mapToGlobal(QPoint()),target->size())).adjusted(-100,-8,100,10);
        if(!grabPixels(region).save(QFileInfo(file).dir().filePath("toolbar-tip.png")))return false;
    }
    if(g.width()<64 || g.height()<36 || tip->fontMetrics().height()<18 ||
       !screen.contains(g) || g.intersects(shield))return false;
    if(avoid){
        const QRect controls(avoid->mapToGlobal(QPoint()),avoid->size());
        if(g.intersects(controls))return false;
    }
    if(qGray(image.pixel(8,g.height()/2))>95)return false;
    if(text.size()>100 && g.height()<tip->fontMetrics().height()*2)return false;
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(target,&leave);
    return !tipWindow();
}

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    QTemporaryDir tmp;
    QDir out(app.arguments().value(1,"toolbar-frames"));
    REQUIRE(tmp.isValid() && out.mkpath("."));
    Assistant assistant(tmp.path(),[]{return false;});
    auto &capture=assistant.overlay;
    QString op;QImage result;
    capture.onDone=[&](QString id,QImage image,QRect){op=id;result=image;};
    auto drag=[&](QPoint from,QPoint to){
        QTest::mousePress(&capture,Qt::LeftButton,{},from);
        QTest::mouseRelease(&capture,Qt::LeftButton,{},to);
    };
    auto *bar=capture.findChild<QFrame*>("tools");
    REQUIRE(bar);
    auto button=[&](QString name){return capture.findChild<QToolButton*>(name);};
    auto start=[&](QSize size,QRect area){
        QImage sample(size,QImage::Format_RGB32);sample.fill(Qt::white);
        capture.begin(sample,app.primaryScreen()->availableGeometry().center()-sample.rect().center());
        drag(area.topLeft(),area.bottomRight());
        QTest::qWait(220);
        DwmFlush();
    };
    auto fits=[&]{
        if(!capture.rect().contains(bar->geometry()) || !bar->isVisible())return false;
        QRegion occupied;
        for(auto *w:bar->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly)){
            if(!w->isVisible())continue;
            if(!bar->rect().contains(w->geometry()) || occupied.intersects(w->geometry()))return false;
            occupied+=w->geometry();
        }
        return true;
    };
    QRect box(270,82,850,360);
    start({1200,680},box);
    REQUIRE(grabPixels(capture.geometry()).save(out.filePath("selection.png")));
    REQUIRE(fits() && !bar->geometry().intersects(box));
    auto *width=capture.findChild<QSpinBox*>();
    auto *color=button("标注颜色");
    REQUIRE(width && color && !width->isVisible() && !color->isVisible());
    auto *text=button("文字");
    REQUIRE(checkTip(text,text->rect().center(),"文字",out.filePath("text-tip.png"),bar));
    for(auto *b:bar->findChildren<QToolButton*>()){
        if(!b->isEnabled() || b==text)continue;
        REQUIRE(checkTip(b,b->rect().center(),b->toolTip(),out.filePath(b->objectName()+"-tip.png"),bar));
    }
    const auto mainPos=bar->geometry();
    QTest::mouseClick(button("矩形"),Qt::LeftButton);
    REQUIRE(width->isVisible() && color->isVisible() && bar->geometry()==mainPos);
    auto *panel=width->parentWidget();
    REQUIRE(panel!=bar && capture.rect().contains(panel->geometry()));
    REQUIRE(panel->y()>bar->geometry().bottom() && !panel->geometry().intersects(box));
    auto styleFits=[&]{
        if(!capture.rect().contains(panel->geometry()) || bar->geometry().intersects(panel->geometry()))return false;
        QRegion occupied;
        for(auto *w:panel->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly)){
            if(!w->isVisible())continue;
            if(!panel->rect().contains(w->geometry()) || occupied.intersects(w->geometry()))return false;
            occupied+=w->geometry();
        }
        return true;
    };
    auto *blue=button("蓝色"),*thick=button("粗线");
    REQUIRE(blue && thick && blue->isVisible() && thick->isVisible());
    REQUIRE(styleFits() && button("中线")->isChecked() && button("红色")->isChecked());
    REQUIRE(capture.grab().save(out.filePath("rectangle-style.png")));
    REQUIRE(capture.grab(bar->geometry().united(panel->geometry()).adjusted(-8,-8,8,8)).save(out.filePath("style.png")));
    REQUIRE(checkTip(button("矩形"),button("矩形")->rect().center(),"矩形",out.filePath("active-tip.png"),panel));
    QTest::mouseClick(button("矩形"),Qt::LeftButton);
    REQUIRE(!width->isVisible() && !color->isVisible());
    QTest::mouseClick(button("画笔"),Qt::LeftButton);
    REQUIRE(width->isVisible() && color->isVisible() && bar->geometry()==mainPos);
    REQUIRE(checkTip(width->findChild<QLineEdit*>(),width->findChild<QLineEdit*>()->rect().center(),
                     width->toolTip(),out.filePath("width-tip.png"),panel));
    REQUIRE(width->findChild<QLineEdit*>()->font().pixelSize()>=width->width()/3);
    auto *less=button("减小线宽"),*more=button("增大线宽");
    REQUIRE(less && more && less->isVisible() && more->isVisible());
    REQUIRE(less->geometry().right()<width->x() && more->x()>width->geometry().right());
    REQUIRE(!less->icon().isNull() && !more->icon().isNull());
    QTest::mouseClick(more,Qt::LeftButton);
    REQUIRE(width->value()==4);
    width->setValue(16);
    REQUIRE(!more->isEnabled() && less->isEnabled());
    width->setValue(2);
    QTest::mouseClick(less,Qt::LeftButton);
    REQUIRE(width->value()==1 && !less->isEnabled());
    width->setValue(3);
    QTest::mouseClick(&capture,Qt::RightButton,{},box.center());
    REQUIRE(!panel->isVisible() && bar->isVisible());
    for(QString name:{"矩形","形状选项","箭头","箭头选项","画笔","文字","马赛克",
                      "撤销","重做","重选","长图","保存","贴图","取消","copy"}){
        auto *b=button(name);
        REQUIRE(b && !b->icon().isNull() && !b->toolTip().isEmpty() && b->isVisible());
        REQUIRE(b->geometry().center().y()==button("矩形")->geometry().center().y());
    }
    REQUIRE(!button("撤销")->isEnabled() && !button("重做")->isEnabled());
    auto choose=[&](QString list,QString name,QString file){
        const auto closed=button(list)->icon().pixmap(24,24).toImage();
        button(list)->click();
        QTest::qWait(350);
        auto *menu=qobject_cast<QMenu*>(app.activePopupWidget());
        if(!menu || !menu->screen()->availableGeometry().contains(menu->geometry()))return false;
        if(closed==button(list)->icon().pixmap(24,24).toImage())return false;
        DwmFlush();
        if(!grabPixels(menu->geometry()).save(out.filePath(file)))return false;
        if(file=="shapes.png" && capture.geometry().contains(menu->geometry())){
            const QRect area=bar->geometry().translated(capture.pos()).united(menu->geometry());
            if(!grabPixels(area.adjusted(0,-10,8,8).intersected(capture.geometry())).save(out.filePath("with-shapes.png")))return false;
        }
        const QStringList expected=list=="形状选项" ? QStringList{"矩形","椭圆"}
                                                   : QStringList{"单向箭头","双向箭头","直线"};
        QStringList labels;
        QRect target;
        for(auto *entry:menu->actions()){
            const auto row=menu->actionGeometry(entry);
            if(!entry->icon().isNull() || row.height()<36){
                qWarning()<<list<<entry->text()<<"has icon"<<!entry->icon().isNull()<<"height"<<row.height();
                return false;
            }
            labels<<entry->text();
            if(entry->text()==name)target=row;
        }
        if(labels!=expected || target.isEmpty())return false;
        QTest::mouseClick(menu,Qt::LeftButton,{},target.center());
        QTest::qWait(80);
        auto *primary=button(list=="形状选项"?"矩形":"箭头");
        return !app.activePopupWidget() && closed==button(list)->icon().pixmap(24,24).toImage()
            && primary->text()==name && !primary->icon().isNull();
    };
    REQUIRE(choose("形状选项","椭圆","shapes.png"));
    REQUIRE(width->isVisible() && color->isVisible());
    drag(box.topLeft()+QPoint(60,60),box.topLeft()+QPoint(240,200));
    REQUIRE(button("撤销")->isEnabled());
    button("撤销")->click();
    REQUIRE(!button("撤销")->isEnabled() && button("重做")->isEnabled());
    button("重做")->click();
    REQUIRE(choose("箭头选项","双向箭头","arrows.png"));
    REQUIRE(width->isVisible() && color->isVisible());
    drag(box.topLeft()+QPoint(320,65),box.topLeft()+QPoint(520,65));
    REQUIRE(choose("箭头选项","直线","lines.png"));
    drag(box.topLeft()+QPoint(320,150),box.topLeft()+QPoint(520,150));
    REQUIRE(choose("箭头选项","单向箭头","single.png"));
    drag(box.topLeft()+QPoint(320,240),box.topLeft()+QPoint(520,240));
    button("copy")->click();
    REQUIRE(op=="copy" && result.size()==box.size());
    REQUIRE(result.pixelColor(60,60)==Qt::white && result.pixelColor(150,60)!=Qt::white);
    REQUIRE(result.pixelColor(1,1)==Qt::white);
    for(int y:{65,150,240}){
        REQUIRE(result.pixelColor(420,y)!=Qt::white);
        REQUIRE((result.pixelColor(329,y+4)!=Qt::white)==(y==65));
        REQUIRE((result.pixelColor(510,y+4)!=Qt::white)==(y!=150));
    }
    start({420,520},{20,270,380,230});
    REQUIRE(fits() && bar->geometry().bottom()<270);
    auto narrow=capture.grab().toImage();
    REQUIRE(narrow.save(out.filePath("narrow.png")));
    REQUIRE(narrow.pixelColor(30,290)==Qt::white);
    button("画笔")->click();
    REQUIRE(panel->isVisible() && panel->geometry().bottom()<bar->y());
    REQUIRE(styleFits());
    QTest::mouseClick(blue,Qt::LeftButton);
    QTest::mouseClick(thick,Qt::LeftButton);
    REQUIRE(blue->isChecked() && thick->isChecked() && width->value()==6);
    REQUIRE(!button("红色")->isChecked() && !button("中线")->isChecked());
    REQUIRE(capture.grab().save(out.filePath("brush-style.png")));
    button("重选")->click();
    REQUIRE(!bar->isVisible() && !panel->isVisible());
    drag({60,40},{310,180});
    REQUIRE(bar->isVisible() && !panel->isVisible());
    button("画笔")->click();
    REQUIRE(blue->isChecked() && thick->isChecked());
    drag({90,90},{230,90});
    button("copy")->click();
    REQUIRE(result.pixelColor(80,50)==QColor("#10afff"));
    REQUIRE(result.pixelColor(80,52)==QColor("#10afff") && result.pixelColor(80,54)==Qt::white);
    start({420,520},{20,270,380,230});
    button("取消")->click();
    REQUIRE(op=="cancel" && !capture.isVisible());
    QImage pattern(1000,560,QImage::Format_RGB32);
    for(int y=0;y<pattern.height();++y)for(int x=0;x<pattern.width();++x)
        pattern.setPixel(x,y,((x/4+y/4)%2)?qRgb(242,251,247):qRgb(54,130,109));
    const QRect canvas(80,70,840,310);
    auto original=pattern.copy(canvas);
    capture.begin(pattern,app.primaryScreen()->availableGeometry().center()-pattern.rect().center(),canvas);
    button("马赛克")->click();
    REQUIRE(width->isVisible() && !color->isVisible() && !blue->isVisible() && styleFits());
    REQUIRE(button("马赛克")->toolTip().contains("涂抹"));
    REQUIRE(width->toolTip().contains("笔刷"));
    REQUIRE(capture.cursor().shape()==Qt::BitmapCursor);
    auto dab=[&](QPoint point){QTest::mouseClick(&capture,Qt::LeftButton,{},canvas.topLeft()+point);};
    width->setValue(1);
    const auto small=capture.cursor().pixmap().width();
    dab({90,90});
    width->setValue(16);
    REQUIRE(capture.cursor().pixmap().width()>small);
    dab({240,90});
    dab({0,240});
    width->setValue(7);
    QTest::mousePress(&capture,Qt::LeftButton,{},canvas.topLeft()+QPoint(360,120));
    for(int x=361;x<=740;x+=5){
        const auto p=canvas.topLeft()+QPoint(x,145+qRound(65*qSin((x-360)/50.)));
        QMouseEvent move(QEvent::MouseMove,p,capture.mapToGlobal(p),Qt::NoButton,Qt::LeftButton,{});
        QApplication::sendEvent(&capture,&move);
    }
    QTest::mouseRelease(&capture,Qt::LeftButton,{},canvas.topLeft()+QPoint(750,210));
    REQUIRE(capture.cursor().shape()==Qt::BitmapCursor);
    REQUIRE(capture.grab().save(out.filePath("mosaic-preview.png")));
    button("画笔")->click();
    REQUIRE(width->toolTip().contains("线宽"));
    REQUIRE(capture.cursor().shape()==Qt::CrossCursor);
    button("copy")->click();
    REQUIRE(result.size()==canvas.size());
    REQUIRE(result.pixel(90,90)!=original.pixel(90,90) && result.pixel(90,110)==original.pixel(90,110));
    REQUIRE(result.pixel(240,110)!=original.pixel(240,110) && result.pixel(285,135)==original.pixel(285,135));
    REQUIRE(result.pixel(0,240)!=original.pixel(0,240) && result.pixel(839,240)==original.pixel(839,240));
    REQUIRE(result.pixel(450,208)!=original.pixel(450,208) && result.pixel(450,120)==original.pixel(450,120));
    REQUIRE(result.save(out.filePath("mosaic-output.png")));
    start({320,480},{20,30,270,230});
    button("文字")->click();
    REQUIRE(width->isVisible() && color->isVisible() && styleFits());
    REQUIRE(capture.grab().save(out.filePath("small-style.png")));
    REQUIRE(fits() && width->width()>=width->fontMetrics().horizontalAdvance("16")+6);
    button("取消")->click();
    const auto area=app.primaryScreen()->availableGeometry();
    QImage blank(160,120,QImage::Format_RGB32);
    blank.fill(Qt::white);
    Pin pin(blank);
    pin.move(area.bottomRight()-QPoint(160,120));
    pin.show();
    QTest::qWait(100);
    REQUIRE(checkTip(&pin,{150,110},pin.toolTip(),out.filePath("pin-tip.png")));
    pin.hide();
    assistant.pet.apply(Profile{});
    assistant.pet.move(area.center());
    assistant.pet.show();
    assistant.pet.toggleMenu();
    auto *ring=assistant.pet.ringButton("capture");
    REQUIRE(ring && checkTip(ring,ring->rect().center(),ring->toolTip(),out.filePath("ring-tip.png")));
    assistant.pet.closeMenu();
    assistant.pet.hide();
    Profile profile;
    const auto path="C:/"+QString("SampleFolder/").repeated(14)+"Mochi.exe";
    profile.scenes={{"工作",{},{{path,{},0,true}}}};
    assistant.settings.openPage(profile,0);
    QTest::qWait(300);
    auto *table=assistant.settings.findChild<QTableWidget*>();
    REQUIRE(table && table->item(0,0));
    REQUIRE(checkTip(table->viewport(),table->visualItemRect(table->item(0,0)).center(),path,out.filePath("path-tip.png")));
    REQUIRE(checkTip(table->viewport(),table->viewport()->rect().center(),table->toolTip(),out.filePath("table-tip.png")));
    assistant.settings.hide();
    pin.show();
    const QPoint local(90,80);
    QHelpEvent help(QEvent::ToolTip,local,pin.mapToGlobal(local));
    QApplication::sendEvent(&pin,&help);
    REQUIRE(tipWindow());
    auto tipCenter=tipWindow()->geometry().center();
    QMouseEvent move(QEvent::MouseMove,pin.mapFromGlobal(tipCenter),tipCenter,Qt::NoButton,Qt::NoButton,{});
    QApplication::sendEvent(&pin,&move);
    REQUIRE(!tipWindow());
    QApplication::sendEvent(&pin,&help);
    REQUIRE(tipWindow());
    assistant.perform("capture");
    REQUIRE(!tipWindow());
    return 0;
}

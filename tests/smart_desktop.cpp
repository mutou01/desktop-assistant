#include "assistant.h"
#include <QGroupBox>
#include <QScreen>
#include <QStyleHints>
#include <QTest>
#include <QTemporaryDir>
#include <dwmapi.h>
#include <cstdio>
#define CHECK(x) do{if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(false)

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    QDir out(app.arguments().value(1,"smart-frames"));CHECK(out.mkpath("."));
    const auto center=app.primaryScreen()->availableGeometry().center();
    QWidget host(nullptr,Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint);
    host.setGeometry(QRect(center-QPoint(480,340),QSize(960,680)));
    host.setStyleSheet("background:white; border:none;");
    QGroupBox group(&host);group.setGeometry(100,96,530,368);group.setAccessibleName("区域");
    host.show();host.raise();QTest::qWait(160);DwmFlush();
    const QPoint origin=host.geometry().topLeft();
    auto sample=host.grab().toImage().convertToFormat(QImage::Format_RGB32);
    CHECK(sample.pixel(99,220)==sample.pixel(100,220));
    Capture cap;QRect result;
    cap.onDone=[&](QString op,QImage,QRect box){if(op=="copy")result=box.translated(-origin);};
    QPoint point(310,250);
    auto move=[&](QPoint at){
        QMouseEvent e(QEvent::MouseMove,at,at+origin,Qt::NoButton,Qt::NoButton,{});
        QApplication::sendEvent(&cap,&e);
    };
    cap.begin(sample,origin);QTest::qWait(70);move(point);QTest::qWait(450);
    cap.grab().save(out.filePath("group.png"));
    QTest::mouseClick(&cap,Qt::LeftButton,{},point);QTest::keyClick(&cap,Qt::Key_Return);
    qInfo()<<"UIA"<<result<<group.geometry();CHECK(result==group.geometry());
    // A borderless link row is visible to UI Automation but has no pixel edges.
    // Check each frame before giving the asynchronous inspector time to respond.
    const QRect row(70,175,804,52),nextRow(70,231,804,52);
    group.setGeometry(row);
    QGroupBox sibling(&host);sibling.setGeometry(nextRow);sibling.setAccessibleName("下一行");sibling.show();
    QTest::qWait(120);
    sample=host.grab().toImage().convertToFormat(QImage::Format_RGB32);
    cap.begin(sample,origin);move(row.center());QTest::qWait(450);
    const auto first=cap.grab().toImage();
    const auto stable=[&](const QImage &frame){
        return frame.pixelColor(75,174)==QColor("#16c590") &&
               frame.pixelColor(75,200)==Qt::white && frame.pixelColor(10,10)!=Qt::white;
    };
    CHECK(stable(first));
    int lost=0;
    for(int x=120;x<=840;x+=15){
        move({x,180+(x%41)});
        if(!stable(cap.grab().toImage()))++lost;
    }
    qInfo()<<"row frames lost"<<lost<<"/ 49";
    CHECK(lost==0);
    const QPoint edge=row.bottomRight();
    move(edge);
    CHECK(stable(cap.grab().toImage()));
    QTest::mouseClick(&cap,Qt::LeftButton,{},edge);QTest::keyClick(&cap,Qt::Key_Return);
    CHECK(result==row);
    cap.begin(sample,origin);move(row.center());QTest::qWait(450);
    CHECK(stable(cap.grab().toImage()));
    move(nextRow.center());QTest::qWait(450);
    QTest::mouseClick(&cap,Qt::LeftButton,{},nextRow.center());QTest::keyClick(&cap,Qt::Key_Return);
    CHECK(result==nextRow);
    host.hide();
    QTemporaryDir temp;CHECK(temp.isValid());
    Assistant assistant(temp.path(),[]{return false;});
    Profile model;auto &settings=assistant.settings;
    settings.setWindowFlag(Qt::WindowStaysOnTopHint);settings.openPage(model,2);settings.move(center-settings.rect().center());QTest::qWait(170);
    CHECK(!app.applicationVersion().isEmpty());
    if(app.arguments().size()>2)CHECK(app.applicationVersion().section('.',0,2)==app.arguments().at(2));
    settings.grab().save(out.filePath("privacy.png"));
    assistant.perform("capture");QTest::qWait(210);
    CHECK(settings.isVisible() && assistant.overlay.isVisible());
    const QPoint title=settings.mapToGlobal(QPoint(385,-12));
    auto &overlay=assistant.overlay;
    QMouseEvent e(QEvent::MouseMove,title-overlay.pos(),title,Qt::NoButton,Qt::NoButton,{});
    QApplication::sendEvent(&overlay,&e);QTest::qWait(150);
    QRect captured;
    auto done=overlay.onDone;
    overlay.onDone=[&](QString op,QImage,QRect r){if(op=="copy")captured=r;done("cancel",{},{});};
    QTest::mouseClick(&overlay,Qt::LeftButton,{},title-overlay.pos());QTest::keyClick(&overlay,Qt::Key_Return);
    qInfo()<<"Toolbox"<<captured<<settings.frameGeometry();
    CHECK(captured.contains(settings.geometry().adjusted(3,3,-3,-3)) && settings.frameGeometry().adjusted(-5,-5,5,5).contains(captured));
    settings.hide();
    // Reproducible desktop fixture. Target rectangles below are independent of detector output.
    host.show();host.raise();QTest::qWait(100);
    sample.fill(QColor("#edf2f3"));
    QPainter paint(&sample);
    paint.setRenderHint(QPainter::Antialiasing);
    auto tile=[&](QRect box,QColor color){paint.setBrush(color);paint.setPen(Qt::NoPen);paint.drawRoundedRect(box,14,14);};
    tile({24,22,208,636},QColor("#D7E8E3"));
    tile({254,22,680,368},Qt::white);
    tile({254,410,680,248},Qt::white);
    paint.drawPixmap(70,65,112,112,catPortrait(112));
    auto text=[&](int x,int y,int size,QString label,QColor ink=QColor("#133E37")){
        font.setPixelSize(size);paint.setFont(font);paint.setPen(ink);paint.drawText(x,y,label);
    };
    text(84,211,22,"项目笔记");text(66,308,18,"本周讨论");text(66,363,18,"任务清单");
    text(284,68,22,"周五   ·   界面评审");
    tile({288,94,360,84},QColor("#DAF6DE"));
    text(308,128,17,"截图时，把鼠标移到图片上。");text(308,155,17,"滚轮可以切换选区大小。");
    QLinearGradient tint(0,220,0,353);tint.setColorAt(0,QColor("#244956"));tint.setColorAt(1,QColor("#186B63"));
    paint.fillRect(288,200,360,158,tint);
    for(int i=0;i<12;++i)paint.fillRect(314+i*25,326-(i*23%78+16),13,i*23%78+16,QColor("#87DEBD"));
    text(312,235,16,"最近 12 周",Qt::white);
    tile({674,94,232,264},QColor("#ECF0FC"));text(697,138,19,"版本计划");text(697,183,16,"智能选区");text(697,218,16,"像素取色");
    text(282,454,20,"测试记录");
    for(int i=0;i<5;++i)paint.fillRect(286+i*154,482,1,145,QColor("#83a79c"));
    for(int i=0;i<4;++i)paint.fillRect(286,482+i*48,617,1,QColor("#83a79c"));
    text(308,512,16,"场景");text(465,512,16,"界面");text(619,512,16,"选区");text(773,512,16,"输出");
    text(308,562,16,"笔记");text(308,610,16,"表格");paint.end();
    int count=0,hits=0;
    auto checkAreas=[&](QRect expected,QList<QPoint> points){
        for(auto pt:points){
            cap.begin(sample,origin);move(pt);
            if(pt==QPoint(343,231))cap.grab().save(out.filePath("smart.png"));
            QTest::mouseClick(&cap,Qt::LeftButton,{},pt);QTest::keyClick(&cap,Qt::Key_Return);
            ++count;
            if(result==expected)++hits;
            else qInfo()<<"miss"<<pt<<result<<"expected"<<expected;
        }
    };
    checkAreas({24,22,208,636},{{50,250},{122,301},{179,456}});
    checkAreas({254,22,680,368},{{315,61},{705,69},{661,197}});
    checkAreas({288,94,360,84},{{351,124},{560,139},{459,148}});
    checkAreas({288,200,360,158},{{343,231},{400,283},{522,318}});
    checkAreas({674,94,232,264},{{702,120},{761,210},{842,316}});
    checkAreas({254,410,680,248},{{310,449},{601,464},{273,535}});
    checkAreas({286,482,617,145},{{300,510},{501,550},{785,609}});
    checkAreas(sample.rect(),{{5,5},{940,218},{240,396}});
    qInfo()<<"exact"<<hits<<"/"<<count;
    CHECK(hits*10>=count*9);
    // Crossing the repeated bars should not lose the image or lock the whole window.
    cap.begin(sample,origin);move({522,318});
    QTest::mouseClick(&cap,Qt::LeftButton,{},QPoint(522,318));QTest::keyClick(&cap,Qt::Key_Return);
    CHECK(result==QRect(288,200,360,158));
    cap.begin(sample,origin);move({343,231});
    auto preview=cap.grab().toImage();
    CHECK(preview.pixelColor(517,348)==sample.pixelColor(517,348));
    QTest::keyClick(&cap,Qt::Key_Escape);
    // Measure synchronous mouse handling through the widget paint, separate from optional UIA enrichment.
    const QRect desktop=app.primaryScreen()->geometry();
    host.setGeometry(desktop);host.show();host.raise();QTest::qWait(120);
    QImage large(desktop.size(),QImage::Format_RGB32);large.fill(Qt::white);
    QPainter grid(&large);
    for(int x=28;x<desktop.width()-20;x+=85)grid.fillRect(x,24,1,desktop.height()-48,QColor("#739BA6"));
    for(int y=24;y<desktop.height()-20;y+=40)grid.fillRect(28,y,desktop.width()-52,1,QColor("#739BA6"));
    grid.end();
    cap.begin(large,desktop.topLeft());QTest::qWait(75);
    QList<double> times;
    for(int i=0;i<36;i++){
        QPoint at(70+(i*113)%(desktop.width()-140),55+(i*61)%(desktop.height()-110));
        QMouseEvent ev(QEvent::MouseMove,at,at+desktop.topLeft(),Qt::NoButton,Qt::NoButton,{});
        QElapsedTimer watch;watch.start();QApplication::sendEvent(&cap,&ev);cap.repaint();
        times.append(watch.nsecsElapsed()/1e6);
    }
    QTest::keyClick(&cap,Qt::Key_Escape);host.hide();
    std::sort(times.begin(),times.end());
    qInfo()<<desktop.size()<<app.primaryScreen()->logicalDotsPerInch()<<"move+paint ms median/p95/max"<<times[18]<<times[34]<<times.last();
    CHECK(times[34]<30.);
}

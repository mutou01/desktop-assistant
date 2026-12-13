#include "assistant.h"
#include <QTest>
#include <QCheckBox>
#include <QTemporaryDir>
#include <cstdio>
#define CHECK(x) do{if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(false)

int main(int argc,char **argv){
    QApplication app(argc,argv);
    QImage page(900,630,QImage::Format_RGB32);
    page.fill(QColor("#edf1f5"));
    const QRect card(90,85,652,416),photo(125,127,420,242);
    QPainter p(&page);
    p.fillRect(card,Qt::white);
    p.fillRect(photo,QColor("#286B61"));
    p.end();
    Capture cap;
    QPoint point(230,245);
    const QPoint origin(-800,40);
    QRect result;
    QImage output;
    cap.onDone=[&](QString op,QImage image,QRect box){if(op=="copy"){result=box;output=image;}};
    auto move=[&](QPoint at){
        QMouseEvent e(QEvent::MouseMove,at,at+origin,Qt::NoButton,Qt::NoButton,{});
        QApplication::sendEvent(&cap,&e);
    };
    auto start=[&]{cap.begin(page,origin);move(point);};
    auto confirm=[&]{
        result={};QTest::mouseClick(&cap,Qt::LeftButton,{},point);
        QTest::keyClick(&cap,Qt::Key_Return);
        qInfo()<<"copied"<<result.translated(-origin);
    };
    auto wheel=[&](int delta){
        QWheelEvent event(point,point+origin,{},{0,delta},{},{},Qt::NoScrollPhase,false);
        QApplication::sendEvent(&cap,&event);
    };
    start();confirm();
    CHECK(result==photo.translated(origin) && output==page.copy(photo));
    start();wheel(120);move(point+QPoint(1,0));confirm();
    CHECK(result==card.translated(origin));
    // A wheel-selected parent must survive a long traversal of its child.
    start();wheel(120);move({510,300});move(point);confirm();
    CHECK(result==card.translated(origin));
    // A child from the old cursor position is no longer eligible after moving.
    start();wheel(120);move({680,470});
    const auto savedPoint=point;
    point={680,470};wheel(-120);confirm();
    CHECK(result==card.translated(origin));
    point=savedPoint;
    // Automatic parent recommendations can still refine to an inner image.
    cap.begin(page,origin);move({680,470});move(point);confirm();
    CHECK(result==photo.translated(origin));
    start();wheel(120);move({510,300});move(point);wheel(-120);confirm();
    CHECK(result==photo.translated(origin));
    start();wheel(120);move({850,560});move(point);confirm();
    CHECK(result==photo.translated(origin));
    // On this row the left edge blends into the background for eleven pixels.
    // Verify that the local pixel detector can miss there without losing a
    // previously found region.
    const QImage originalPage=page;
    const QRect strip(90,208,650,52);
    page.fill(Qt::white);p.begin(&page);
    p.fillRect(strip,QColor("#a4d5ea"));p.fillRect(90,222,1,11,Qt::white);p.end();
    const QPoint gap(455,227);
    start();move(gap);point=gap;confirm();
    CHECK(result==strip.translated(origin) && output==page.copy(strip));
    point=savedPoint;page=originalPage;
    start();wheel(240);wheel(-120);confirm();CHECK(result==card.translated(origin));
    start();wheel(240);confirm();CHECK(result==page.rect().translated(origin));
    start();QTest::keyPress(&cap,Qt::Key_Shift);
    QTest::mouseClick(&cap,Qt::LeftButton,Qt::ShiftModifier,point);
    CHECK(!cap.findChild<QFrame*>("tools")->isVisible());
    QTest::mousePress(&cap,Qt::LeftButton,Qt::ShiftModifier,point);
    QTest::mouseRelease(&cap,Qt::LeftButton,Qt::ShiftModifier,{390,340});
    QTest::keyRelease(&cap,Qt::Key_Shift);QTest::keyClick(&cap,Qt::Key_Return);
    CHECK(output==page.copy(230,245,161,96));
    // One-pixel grid on a plain page. Select the whole table, including the frame.
    page.fill(Qt::white);p.begin(&page);
    for(int x=100;x<=700;x+=120)p.fillRect(x,100,1,301,Qt::gray);
    for(int y=100;y<=400;y+=60)p.fillRect(100,y,601,1,Qt::gray);
    p.end();
    start();confirm();CHECK(output==page.copy(100,100,601,301));
    // A rounded message bubble with several lines, with the cursor over text.
    page.fill(QColor("#F1F2F3"));p.begin(&page);p.setPen(Qt::NoPen);
    p.setBrush(QColor("#AAEF91"));p.drawRoundedRect(QRect(135,180,560,115),15,15);
    p.setPen(Qt::black);p.setFont(QFont("Arial",16));
    p.drawText(151,215,"Meeting notes");p.drawText(151,247,"Please review the draft before Friday.");p.end();
    start();confirm();CHECK(output==page.copy(135,180,560,115));
    page.fill(Qt::white);p.begin(&page);p.fillRect(0,0,252,630,QColor("#F1F3F5"));p.end();
    start();confirm();CHECK(output.size()==QSize(252,630));
    auto right=[&]{QTest::mouseClick(&cap,Qt::RightButton,{},point);};
    auto bar=cap.findChild<QFrame*>("tools");
    start();QTest::mouseClick(&cap,Qt::LeftButton,{},point);right();
    CHECK(cap.isVisible() && !bar->isVisible());
    QTest::mousePress(&cap,Qt::LeftButton,{},point);right();
    QTest::mouseRelease(&cap,Qt::LeftButton,{},QPoint(299,330));
    CHECK(cap.isVisible() && !bar->isVisible());
    QTest::mouseClick(&cap,Qt::LeftButton,{},point);
    auto shape=bar->findChild<QToolButton*>("矩形");shape->click();
    QTest::mousePress(&cap,Qt::LeftButton,{},QPoint(45,80));
    QTest::mouseRelease(&cap,Qt::LeftButton,{},QPoint(165,154));
    right();CHECK(!shape->isChecked() && bar->isVisible());
    right();CHECK(bar->isVisible() && bar->findChild<QToolButton*>("撤销")->isEnabled());
    bar->findChild<QToolButton*>("重选")->click();CHECK(!bar->isVisible());
    right();CHECK(!cap.isVisible());
    // Keep the actual desktop clipboard untouched.
    CHECK(app.platformName()=="offscreen");
    page.fill(QColor("#EDCA42"));page.setPixelColor(231,245,QColor("#D04E8F"));
    start();QTest::keyClick(&cap,Qt::Key_Right);
    auto lens=cap.grab().toImage();
    int cross=0;
    for(int y=30;y<600;++y)for(int x=30;x<870;++x)
        if(lens.pixelColor(x,y)==QColor("#16c590"))++cross;
    CHECK(cross>260);
    QTest::keyClick(&cap,Qt::Key_C,Qt::ControlModifier);
    CHECK(!cap.isVisible() && app.clipboard()->text()=="#D04E8F");
    for(QString tag:{"CanUploadToCloudClipboard","CanIncludeInClipboardHistory","ExcludeClipboardContentFromMonitorProcessing"})
        CHECK(app.clipboard()->mimeData()->data("application/x-qt-windows-mime;value=\""+tag+"\"")==QByteArray(4,0));
    start();QTest::mouseClick(&cap,Qt::LeftButton,{},point);
    QTest::keyClick(&cap,Qt::Key_C,Qt::ControlModifier);CHECK(output==page);
    QTemporaryDir temp;CHECK(temp.isValid());
    Assistant assistant(temp.path(),[]{return false;});
    auto &settings=assistant.settings;
    settings.openPage(Profile{},2);
    auto *smart=settings.findChild<QCheckBox*>("智能选区");
    auto *zoom=settings.findChild<QCheckBox*>("像素放大镜");
    CHECK(smart && zoom && smart->isChecked() && zoom->isChecked());
    smart->click();CHECK(settings.commit(settings.value()).isEmpty());
    settings.openPage(Profile::load(temp.filePath("profile.json")),2);
    CHECK(!smart->isChecked() && zoom->isChecked());
    zoom->click();CHECK(settings.commit(settings.value()).isEmpty());
    settings.openPage(Profile::load(temp.filePath("profile.json")),2);
    CHECK(!zoom->isChecked() && !smart->isChecked());settings.hide();
    assistant.beginCapture(page,origin);
    auto &overlay=assistant.overlay;
    QMouseEvent hover(QEvent::MouseMove,point,point+origin,Qt::NoButton,Qt::NoButton,{});
    QApplication::sendEvent(&overlay,&hover);
    CHECK(overlay.grab().toImage().pixelColor(320,320)!=page.pixelColor(320,320));
    QTest::mouseClick(&overlay,Qt::LeftButton,{},point);
    CHECK(!overlay.findChild<QFrame*>("tools")->isVisible());
    QTest::keyClick(&overlay,Qt::Key_Escape);
    // A large grid must not be truncated to the nearest ten lines on either side.
    page.fill(Qt::white);p.begin(&page);
    for(int x=30;x<=870;x+=40)p.fillRect(x,35,1,561,Qt::gray);
    for(int y=35;y<=595;y+=28)p.fillRect(30,y,841,1,Qt::gray);
    p.end();start();confirm();CHECK(output==page.copy(30,35,841,561));
    page.fill(QColor("#E1E6E8"));p.begin(&page);p.fillRect(card,Qt::white);
    p.fillRect(186,227,95,40,QColor("#137658"));p.end();
    start();confirm();CHECK(result==card.translated(origin));
    start();wheel(-120);confirm();CHECK(result==QRect(186,227,95,40).translated(origin));
    start();wheel(120);move({735,470});move(point);confirm();CHECK(result==card.translated(origin));
    // A photo with a busy interior and one edge partly blending into the page.
    page.fill(Qt::white);QRandomGenerator rng(142);
    for(int y=127;y<=368;++y)for(int x=125;x<=544;++x)
        page.setPixel(x,y,rng.generate()|0xff000000);
    page.setPixel(125,245,qRgb(255,255,255));
    start();confirm();CHECK(output==page.copy(photo));
    page.fill(Qt::white);p.begin(&page);
    for(int x=100;x<=700;x+=120)p.fillRect(x,100,1,301,Qt::gray);
    for(int y=100;y<=400;y+=60)p.fillRect(100,y,601,1,Qt::gray);
    p.end();point={340,220};start();confirm();CHECK(output==page.copy(100,100,601,301));
}

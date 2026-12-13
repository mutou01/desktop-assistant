#include "assistant.h"
#include <QContextMenuEvent>
#include <QColorDialog>
#include <QInputDialog>
#include <QPlainTextEdit>
#include <QScreen>
#include <QSpinBox>
#include <QTableWidget>
#include <QStyle>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>
#include <dwmapi.h>
#include <cstdio>

// Check the composited popup. Rendering a QWidget into a pixmap can hide
// discrepancies between native text scaling and the menu's layout metrics.
static bool checkMenu(QMenu *menu,QString path,int expected=0,int expectedKeys=0){
    if(!menu || !menu->isVisible())return false;
    DwmFlush();
    const QImage image=grabPixels(menu->geometry());
    if(image.isNull() || !image.save(path))return false;
    bool ok=menu->screen()->availableGeometry().contains(menu->geometry());
    std::printf("%s %dx%d DPI=%.0f inBounds=%d\n",qPrintable(path),image.width(),image.height(),
                menu->screen()->logicalDotsPerInch(),int(ok));
    int count=0,last=-1,shortcutLeft=-1,keyCount=0;
    const QFontMetrics fm(menu->font(),menu);
    for(auto action:menu->actions()){
        if(!action->isVisible() || action->isSeparator())continue;
        auto row=menu->actionGeometry(action);
        if(row.isEmpty() || !image.rect().contains(row))return false;
        QString text=action->text();
        text.replace("&&","\u0001").remove('&').replace("\u0001","&");
        const auto label=text.section('\t',0,0).trimmed();
        const auto key=text.section('\t',1);
        // Exclude editor icons and the submenu arrow from the text bounds.
        QRect ink;
        int gap=0,previous=-1,keyStart=-1;
        const int start=row.left()+(expected?5:24);
        const int end=row.right()-(action->menu()?20:5);
        for(int x=start;x<=end;++x){
            for(int y=row.top();y<=row.bottom();++y){
                if(qGray(image.pixel(x,y))>=170)continue;
                ink|=QRect(x,y,1,1);
                if(previous>=0 && x-previous-1>gap){
                    gap=x-previous-1;
                    keyStart=x;
                }
                previous=x;
            }
        }
        bool fits=row.top()>last && row.height()>=36 && menu->actionAt(row.center())==action
            && row.contains(ink.adjusted(-5,-4,5,4)) && ink.height()>=10
            && ink.width()>=fm.horizontalAdvance(label)+fm.horizontalAdvance(key)-6;
        if(expected && !key.isEmpty()){
            ++keyCount;
            std::printf("  label=%d/%d gap=%d key=%d/%d\n",keyStart-gap-ink.left(),
                        fm.horizontalAdvance(label),gap,ink.right()-keyStart+1,fm.horizontalAdvance(key));
            if(shortcutLeft!=-1)fits&=qAbs(shortcutLeft-keyStart)<=4;
            shortcutLeft=keyStart;
            fits&=gap>=fm.height()/2 && keyStart-gap-ink.left()>=fm.horizontalAdvance(label)-5
                && ink.right()-keyStart+1>=fm.horizontalAdvance(key)-6;
        }
        std::printf("  row %d height=%d ink=%dx%d fits=%d\n",count,row.height(),ink.width(),ink.height(),int(fits));
        ok&=fits;
        last=row.bottom();
        ++count;
    }
    return ok && count>0 && (!expected || (count==expected && keyCount==expectedKeys));
}

static bool checkEdit(QWidget *edit,QString path){
    if(!edit || !edit->isVisible())return false;
    auto pos=edit->rect().center();
    QContextMenuEvent event(QContextMenuEvent::Mouse,pos,edit->mapToGlobal(pos));
    // Spin boxes enter a nested event loop, line edits return immediately.
    QTimer inspect;
    inspect.setSingleShot(true);
    bool ok=false;
    QObject::connect(&inspect,&QTimer::timeout,[&]{
        auto *menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
        ok=checkMenu(menu,path);
        if(menu)QTest::keyClick(menu,Qt::Key_Escape);
    });
    inspect.start(350);
    QCoreApplication::sendEvent(edit,&event);
    if(inspect.isActive())QTest::qWait(420);
    return ok;
}

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    app.setQuitOnLastWindowClosed(false);
    QDir out(app.arguments().value(1,"context-frames"));
    QTemporaryDir tmp;
    Profile p;
    p.captureKey="Ctrl+Alt+Shift+F10";
    p.pinKey="Ctrl+Alt+Shift+P";
    p.scenes={{"开发与调试工作区","Ctrl+Alt+Shift+F11",{{tmp.path()}}},{"阅读 & 笔记",{}, {}}};
    if(!tmp.isValid() || !out.mkpath(".") || !p.save(tmp.filePath("profile.json")))return 2;
    Assistant assistant(tmp.path(),[]{return false;});
    assistant.start();
    QTest::qWait(100);
    auto popup=[](){return qobject_cast<QMenu*>(QApplication::activePopupWidget());};
    // Keep cursor-anchored test windows away from the desktop IME candidate strip.
    // Check their original placement first. The corner test below stays in place.
    auto inspectPopup=[&](QString file,int rows,int keys=0){
        auto *menu=popup();
        if(!menu)return false;
        auto area=menu->screen()->availableGeometry();
        if(!area.contains(menu->geometry()))return false;
        menu->move(area.topLeft());
        QTest::qWait(100);
        return checkMenu(menu,out.filePath(file),rows,keys);
    };
    QTest::mouseClick(&assistant.pet,Qt::RightButton);
    QTest::qWait(350);
    auto *main=popup();
    bool ok=inspectPopup("manage.png",8,2);
    if(!main)return 3;
    QAction *group=nullptr;
    for(auto action:main->actions())if(action->menu())group=action;
    if(!group)return 4;
    main->setActiveAction(group);
    QTest::keyClick(main,Qt::Key_Right);
    QTest::qWait(350);
    ok&=popup()==group->menu() && checkMenu(popup(),out.filePath("nested.png"),3,1);
    group->menu()->close();
    main->close();
    main->popup(main->screen()->availableGeometry().bottomRight()-QPoint(2,2));
    QTest::qWait(350);
    ok&=checkMenu(main,out.filePath("corner.png"),8,2);
    auto clickAction=[&](QString title){
        for(auto *action:main->actions()){
            if(action->text()!=title)continue;
            QTest::mouseClick(main,Qt::LeftButton,{},main->actionGeometry(action).center());
            return !main->isVisible();
        }
        return false;
    };
    ok&=clickAction("隐藏桌宠") && !assistant.pet.isVisible();
    std::printf("hide=%d\n",int(!assistant.pet.isVisible()));
    assistant.perform("manage");
    QTest::qWait(350);
    ok&=clickAction("显示桌宠") && assistant.pet.isVisible();
    std::printf("show=%d\n",int(assistant.pet.isVisible()));
    assistant.perform("scenes");
    QTest::qWait(350);
    ok&=popup()==group->menu() && inspectPopup("scenes.png",3,1);
    group->menu()->close();
    // The pixel checks below must sample the fixture, even when another
    // desktop window takes focus between successive editor popups.
    assistant.settings.setWindowFlag(Qt::WindowStaysOnTopHint);
    assistant.perform("settings");
    QTest::qWait(120);
    ok&=checkEdit(assistant.settings.findChild<QLineEdit*>("场景名称"),out.filePath("name.png"));
    auto *table=assistant.settings.findChild<QTableWidget*>();
    ok&=checkEdit(table->cellWidget(0,2),out.filePath("delay.png"));
    table->editItem(table->item(0,0));
    QTest::qWait(80);
    ok&=checkEdit(table->viewport()->findChild<QLineEdit*>(QString(),Qt::FindDirectChildrenOnly),out.filePath("path.png"));
    assistant.settings.openPage(p,1);
    QTest::qWait(100);
    for(auto *field:assistant.settings.findChildren<QLineEdit*>())
        if(field->isVisible() && field->isReadOnly())
            ok&=checkEdit(field,out.filePath("skin.png"));
    p.general.format="JPG";
    assistant.settings.openPage(p,3);
    QTest::qWait(100);
    ok&=checkEdit(assistant.settings.findChild<QLineEdit*>("保存位置"),out.filePath("save-directory.png"));
    ok&=checkEdit(assistant.settings.findChild<QLineEdit*>("文件名前缀"),out.filePath("save-prefix.png"));
    ok&=checkEdit(assistant.settings.findChild<QSpinBox*>("JPG 质量"),out.filePath("jpg-quality.png"));
    assistant.settings.hide();
    QTest::qWait(200);
    p.captureKey.clear();p.pinKey.clear();p.scenes.clear();
    if(!assistant.settings.commit(p).isEmpty())return 5;
    QTest::mouseClick(&assistant.pet,Qt::RightButton);
    QTest::qWait(350);
    ok&=inspectPopup("no-keys.png",8);
    QTest::keyClick(main,Qt::Key_Escape);
    QInputDialog text;
    text.setOption(QInputDialog::UsePlainTextEditForTextInput);
    text.show();QTest::qWait(100);
    auto *editor=text.findChild<QPlainTextEdit*>();
    ok&=editor && checkEdit(editor->viewport(),out.filePath("annotation.png"));
    text.hide();
    QColorDialog colors;
    colors.setOption(QColorDialog::DontUseNativeDialog);
    colors.show();QTest::qWait(100);
    ok&=checkEdit(colors.findChild<QSpinBox*>(),out.filePath("color.png"));
    colors.hide();
    QImage sample(820,540,QImage::Format_RGB32);sample.fill(Qt::white);
    assistant.overlay.begin(sample,app.primaryScreen()->availableGeometry().center()-sample.rect().center(),{40,30,540,250});
    assistant.overlay.findChild<QToolButton*>("画笔")->click();
    QTest::qWait(100);
    ok&=checkEdit(assistant.overlay.findChild<QSpinBox*>(),out.filePath("brush.png"));
    QTest::mouseClick(&assistant.overlay,Qt::RightButton,{},QPoint(10,10));
    ok&=assistant.overlay.isVisible() && !assistant.overlay.findChild<QSpinBox*>()->isVisible();
    QTest::mouseClick(&assistant.overlay,Qt::RightButton,{},QPoint(10,10));
    return ok && !popup() && !assistant.overlay.isVisible()?0:1;
}

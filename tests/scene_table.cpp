#include "settings.h"
#include <QApplication>
#include <QDir>
#include <QHeaderView>
#include <QHoverEvent>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QStyleHints>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>

#define CHECK(condition) do{if(!(condition)){qCritical()<<"FAIL"<<__LINE__<<#condition;return 1;}}while(false)

static QRect inkBounds(const QImage &image,QRect area,int threshold){
    QRect bounds;
    for(int row=area.top();row<=area.bottom();++row)
        for(int col=area.left();col<=area.right();++col)
            if(qGray(image.pixel(col,row))<threshold)bounds|=QRect(col,row,1,1);
    return bounds;
}

static QImage rendered(QWidget *widget){
    return widget->grab().toImage().scaled(widget->size(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
}

int main(int argc,char **argv){
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    QDir out(app.arguments().value(1,"scene-frames"));
    CHECK(out.mkpath("."));
    Profile profile;
    profile.scenes={{"开发",{},{{"E:/DevTool/Clash Verge/clash-verge.exe",{},0,true},
                               {"C:/Apps/Editor.exe","--new-window",500,false},
                               {"D:/Workspace",{},600000,false}}}};
    Settings settings;
    settings.setAttribute(Qt::WA_DontShowOnScreen);
    settings.openPage(profile,0);
    auto *table=settings.findChild<QTableWidget*>();
    CHECK(table && table->rowCount()==3);
    auto *header=table->horizontalHeader();
    for(auto size:{QSize(930,590),QSize(840,530)}){
        settings.resize(size);
        QTest::qWait(60);
        CHECK(settings.grab().save(out.filePath(QString("scene-%1.png").arg(size.width()))));
        const auto titles=rendered(header->viewport());
        const auto cells=rendered(table->viewport());
        const auto grid=rendered(table);
        const auto topLeft=table->viewport()->mapTo(table,QPoint());
        CHECK(grid.pixelColor(6,6)==titles.pixelColor(6,6));
        CHECK(grid.pixelColor(6,topLeft.y()+4)==grid.pixelColor(6,grid.height()-8));
        for(int col:{0,1}){
            const auto bounds=table->visualItemRect(table->item(1,col));
            const auto label=inkBounds(cells,bounds,160);
            CHECK(!label.isEmpty() && label.left()-bounds.left()>=8);
        }
        const QRect column(header->sectionViewportPosition(2),0,header->sectionSize(2),titles.height());
        const auto title=inkBounds(titles,column,180);
        CHECK(!title.isEmpty() && qAbs(title.center().x()-column.center().x())<=2);
        const QRect skipColumn(header->sectionViewportPosition(3),0,header->sectionSize(3),titles.height());
        const auto skipTitle=inkBounds(titles,skipColumn,180);
        CHECK(!skipTitle.isEmpty() && qAbs(skipTitle.center().x()-skipColumn.center().x())<=2);
        for(int row=0;row<table->rowCount();++row){
            const auto cell=table->visualRect(table->model()->index(row,2));
            CHECK(cells.rect().contains(cell));
            const auto digits=inkBounds(cells,cell.adjusted(0,4,-24,-4),160);
            const auto text=QString::number(profile.scenes.first().items[row].delay);
            qInfo()<<size<<text<<"offset"<<digits.center()-cell.center();
            CHECK(digits.width()>=table->fontMetrics().horizontalAdvance(text)-4);
            CHECK(qAbs(digits.center().x()-title.center().x())<=2);
            CHECK(qAbs(digits.center().y()-cell.center().y())<=2);
            const auto skip=table->visualItemRect(table->item(row,3));
            const auto box=inkBounds(cells,skip,220);
            qInfo()<<"checkbox"<<box.size()<<"offset"<<box.center()-skip.center();
            CHECK(box.width()>=15 && box.width()<=20 && qAbs(box.height()-box.width())<=1);
            CHECK(qAbs(box.center().x()-skipTitle.center().x())<=2);
            CHECK(qAbs(box.center().y()-skip.center().y())<=1);
            const auto fill=cells.pixelColor(box.left()+3,box.top()+3);
            if(row==0)CHECK(fill.green()>100 && fill.red()<70);
            else CHECK(fill.lightness()>235);
        }
    }
    const auto path=table->visualItemRect(table->item(1,0));
    const auto sample=path.topLeft()+QPoint(4,4);
    auto *viewport=table->viewport();
    const auto normal=rendered(viewport).pixelColor(sample);
    QHoverEvent hover(QEvent::HoverMove,path.center(),viewport->mapToGlobal(path.center()),QPoint(-1,-1));
    QApplication::sendEvent(viewport,&hover);
    CHECK(rendered(viewport).pixelColor(sample)!=normal);
    auto *delay=qobject_cast<QSpinBox*>(table->cellWidget(1,2));
    CHECK(delay);
    const auto control=rendered(delay);
    const auto buttons=control.rect().adjusted(control.width()-19,6,-1,-6);
    const auto up=inkBounds(control,buttons.adjusted(0,0,0,-buttons.height()/2),180);
    const auto down=inkBounds(control,buttons.adjusted(0,buttons.height()/2,0,0),180);
    CHECK(up.width()>=5 && down.width()>=5);
    QTest::mouseClick(delay,Qt::LeftButton,{},up.center());
    CHECK(delay->value()==600);
    QTest::mouseClick(delay,Qt::LeftButton,{},down.center());
    CHECK(delay->value()==500);
    delay->selectAll();
    QTest::keyClicks(delay,"1250");
    QTest::keyClick(delay,Qt::Key_Return);
    CHECK(settings.value().scenes.first().items[1].delay==1250);
    const auto target=table->visualItemRect(table->item(1,3));
    QTest::mouseClick(table->viewport(),Qt::LeftButton,{},target.center());
    CHECK(table->currentRow()==1 && settings.value().scenes.first().items[1].skip);
    CHECK(table->currentColumn()==3);
    QTest::keyClick(table,Qt::Key_Space);
    CHECK(!settings.value().scenes.first().items[1].skip);
    QTest::mouseClick(table->viewport(),Qt::LeftButton,{},target.center());
    QTest::mouseClick(table->viewport(),Qt::LeftButton,{},target.center()-QPoint(38,0));
    CHECK(settings.value().scenes.first().items[1].skip);
    settings.findChild<QPushButton*>("上移")->click();
    QTemporaryDir temp;
    CHECK(temp.isValid());
    auto file=temp.filePath("profile.json");
    settings.commit=[&](const Profile &value){return value.save(file)?QString():QString("保存失败");};
    settings.findChild<QPushButton*>("保存设置")->click();
    const auto saved=Profile::load(file);
    CHECK(saved.scenes.size()==1 && saved.scenes.first().items.size()==3);
    const auto first=saved.scenes.first().items.first();
    CHECK(first.path=="C:/Apps/Editor.exe" && first.args=="--new-window" && first.delay==1250 && first.skip);
    return 0;
}

#include "capture.h"
#include "menu.h"
#include <QColorDialog>
#include <QPainter>
#include <QSpinBox>

namespace {
// The toolbar icon follows the selected tool. Choice menus use text only.
QIcon glyph(const QString &name,QColor ink={}){
    QPixmap pix(96,96);pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(4,4);
    QColor color("#344b46");
    if(name=="取消")color=QColor("#e95151");
    if(name=="复制")color=QColor("#009d70");
    p.setPen(QPen(color,name=="复制"?2.5:1.85,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    auto line=[&](std::initializer_list<QPointF> points){p.drawPolyline(points.begin(),int(points.size()));};
    if(name=="矩形")p.drawRoundedRect(QRectF(3,4,18,16),2,2);
    else if(name=="椭圆")p.drawEllipse(QRectF(2.5,4,19,16));
    else if(name=="收起")line({{6,15},{12,9},{18,15}});
    else if(name.endsWith("选项"))line({{6,9},{12,15},{18,9}});
    else if(name=="直线" || name.endsWith("箭头")){
        line({{4,20},{20,4}});
        if(name!="直线")line({{9,4},{20,4},{20,15}});
        if(name=="双向箭头")line({{4,10},{4,20},{14,20}});
    }else if(name=="画笔"){
        line({{3,21},{4,16},{17,3},{21,7},{8,20},{3,21}});
        line({{14,6},{18,10}});
    }else if(name=="文字"){
        p.drawRoundedRect(QRectF(2.5,2.5,19,19),2,2);
        line({{7.5,8},{16.5,8}});line({{12,8},{12,17}});
    }else if(name=="马赛克"){
        p.drawRoundedRect(QRectF(2,2,20,20),2,2);
        for(int x=0;x<4;++x)for(int y=0;y<4;++y)
            if((x+y)%2==0)p.fillRect(QRectF(5+3.5*x,5+3.5*y,3.5,3.5),color);
    }else if(name=="标注颜色"){
        p.setPen(QPen(QColor("#cddbd6"),1));p.setBrush(ink);
        p.drawEllipse(QRectF(2,2,20,20));
        p.setPen(QPen(ink.lightness()>160?QColor("#344b46"):QColor(Qt::white),1.8));
        line({{7,12},{17,12}});line({{12,7},{12,17}});
    }else if(name.endsWith("色")){
        p.setPen(QPen(ink==Qt::white?QColor("#cddbd6"):ink,1));p.setBrush(ink);
        p.drawRoundedRect(QRectF(3,3,18,18),2,2);
    }else if(name=="细线" || name=="中线" || name=="粗线"){
        const qreal r=name=="细线"?2.5:name=="中线"?5:7.5;
        p.setPen(Qt::NoPen);p.setBrush(color);
        p.drawEllipse(QPointF(12,12),r,r);
    }else if(name.endsWith("线宽")){
        line({{5,12},{19,12}});
        if(name=="增大线宽")line({{12,5},{12,19}});
    }else if(name=="撤销" || name=="重做"){
        if(name=="重做"){p.translate(24,0);p.scale(-1,1);}
        line({{9,3},{3,9},{9,15}});
        QPainterPath path;path.moveTo(3,9);path.lineTo(15,9);
        path.cubicTo(23,9,23,20,15,20);path.lineTo(9,20);p.drawPath(path);
    }else if(name=="重选"){
        for(int i=0;i<4;++i){
            line({{3,9},{3,3},{9,3}});
            p.translate(24,0);p.rotate(90);
        }
    }else if(name=="长图"){
        line({{3,6},{3,3},{21,3},{21,6}});line({{3,18},{3,21},{21,21},{21,18}});
        line({{3,11},{3,13}});line({{21,11},{21,13}});
        line({{12,7},{12,17}});line({{9,10},{12,7},{15,10}});line({{9,14},{12,17},{15,14}});
    }else if(name=="保存"){
        line({{3,12},{3,21},{21,21},{21,12}});
        line({{12,2},{12,15}});line({{7,10},{12,15},{17,10}});
    }else if(name=="贴图"){
        line({{7,3},{17,3},{15,8},{19,15},{5,15},{9,8},{7,3}});
        line({{12,15},{12,22}});
    }else if(name=="取消"){
        line({{5,5},{19,19}});line({{5,19},{19,5}});
    }else if(name=="复制")line({{3,12},{10,19},{21,5}});
    p.end();
    return QIcon(pix);
}

void describe(QToolButton *button,QString name,QString key={},QColor ink={}){
    button->setText(name);
    button->setAccessibleName(name);
    button->setToolTip(key.isEmpty()?name:name+"  "+key);
    button->setIcon(glyph(name,ink));
}
}

void Capture::buildBar(){
    bar=new QFrame(this);
    stylePanel=new QFrame(this);
    stylePanel->setObjectName("annotationStyle");
    stylePanel->setCursor(Qt::ArrowCursor);
    stylePanel->hide();
    bar->setCursor(Qt::ArrowCursor);
    bar->setObjectName("tools");
    bar->setStyleSheet(R"(
        QFrame#tools,QFrame#annotationStyle{background:#fcfdfb;border:1px solid #cddbd6;border-radius:12px;}
        QFrame#divider{background:#d9e4df;border:0;}
        QToolButton{background:transparent;border:0;border-radius:7px;padding:0;}
        QToolButton:enabled:hover{background:#eaf4ef;}
        QToolButton:checked,QToolButton:pressed{background:#c7f0df;}
        QToolButton#copy{background:#def7ed;}
        QToolButton#copy:hover{background:#bff0dc;}
        QToolButton#取消:hover{background:#ffebea;}
        QSpinBox{background:#edf4f0;color:#254c42;border:1px solid #d5e5dd;
                 border-radius:6px;padding:0;font-family:'Microsoft YaHei UI';}
    )");
    stylePanel->setStyleSheet(bar->styleSheet());
    auto button=[&](QString name,auto fn,QString key={},QList<QWidget*> *items=nullptr){
        auto *b=new QToolButton(items?stylePanel:bar);
        b->setObjectName(name);
        b->setFocusPolicy(Qt::NoFocus);
        b->setCursor(Qt::PointingHandCursor);
        describe(b,name,key,ink);
        connect(b,&QToolButton::clicked,this,fn);
        (items?*items:barItems)<<b;
        return b;
    };
    auto divider=[&]{
        auto *line=new QFrame(bar);line->setObjectName("divider");barItems<<line;
    };
    auto drawingTool=[&](QString name,int id){
        auto *b=button(name,[this,id]{
            int selected=id==0?shapeIndex:id;
            changeTool(tool==selected?-1:selected);
        });
        b->setCheckable(true);
        b->setProperty("tool",id);
        return b;
    };
    auto choices=[&](QToolButton *primary,QString name,QStringList labels){
        auto *menu=new QMenu(bar);
        for(int i=0;i<labels.size();++i){
            const auto label=labels[i];
            menu->addAction(label,[this,primary,i,label]{
                describe(primary,label);
                if(primary==shape){
                    shapeIndex=i;
                    shape->setProperty("tool",i);
                    changeTool(i);
                }else{
                    using Mode=Visnip::ArrowHeadMode;
                    constexpr Mode modes[]={Mode::SingleArrow,Mode::DoubleArrow,Mode::Line};
                    arrowMode=modes[i];
                    changeTool(2);
                }
            });
        }
        auto *toggle=button(name,[this,menu,primary]{
            auto point=bar->mapToGlobal(QPoint(primary->x(),bar->height()+5));
            auto *display=QGuiApplication::screenAt(primary->mapToGlobal(primary->rect().center()));
            if(!display)display=bar->screen();
            styleMenu(*menu,display);
            const auto screen=display->availableGeometry();
            const int height=menu->sizeHint().height();
            const int above=bar->mapToGlobal(QPoint()).y()-height-5;
            if(point.y()+height>screen.bottom()+1 ||
               (bar->geometry().bottom()<selection.top() && above>=screen.top()))
                point.setY(above);
            menu->popup(point);
            for(auto *a:menu->actions())if(a->text()==primary->text())menu->setActiveAction(a);
        });
        connect(menu,&QMenu::aboutToHide,toggle,[toggle,name]{
            toggle->setDown(false);toggle->setIcon(glyph(name));
        });
        connect(menu,&QMenu::aboutToShow,toggle,[toggle]{
            toggle->setDown(true);toggle->setIcon(glyph("收起"));
        });
    };
    shape=drawingTool("矩形",0);
    choices(shape,"形状选项",{"矩形","椭圆"});
    arrow=drawingTool("箭头",2);
    choices(arrow,"箭头选项",{"单向箭头","双向箭头","直线"});
    describe(arrow,"单向箭头");
    drawingTool("画笔",3);drawingTool("文字",4);
    drawingTool("马赛克",5)->setToolTip("马赛克  ·  按住涂抹，＋/－ 调整笔刷");
    divider();
    undoButton=button("撤销",[this]{editor.undo();refresh();},"Ctrl+Z");
    redoButton=button("重做",[this]{editor.redo();refresh();},"Ctrl+Y");
    button("重选",[this]{if(!locked)reselect(QCursor::pos()-origin);});
    divider();
    button("长图",[this]{finish("long");});
    button("保存",[this]{finish("save");},"Ctrl+S");
    button("贴图",[this]{finish("pin");},"F3");
    divider();
    button("取消",[this]{finish("cancel");},"Esc");
    button("复制",[this]{finish("copy");},"Enter")->setObjectName("copy");

    auto *size=new QSpinBox(stylePanel);
    size->setRange(1,16);size->setValue(widthPx);
    size->setButtonSymbols(QAbstractSpinBox::NoButtons);
    size->setAccessibleName("线宽");
    size->setToolTip("线宽 / 字号倍率");size->setAlignment(Qt::AlignCenter);
    auto preset=[&](QString name,int value){
        auto *b=button(name,[size,value]{size->setValue(value);},QString::number(value),&sizeItems);
        b->setCheckable(true);
        b->setChecked(value==widthPx);
        connect(b,&QToolButton::clicked,b,[b]{b->setChecked(true);});
        connect(size,&QSpinBox::valueChanged,b,[b,value](int v){b->setChecked(v==value);});
    };
    preset("细线",1);preset("中线",3);preset("粗线",6);
    auto *less=button("减小线宽",[size]{size->stepDown();},{},&sizeItems);
    sizeItems<<size;
    auto *more=button("增大线宽",[size]{size->stepUp();},{},&sizeItems);
    connect(size,&QSpinBox::valueChanged,this,[this,size,less,more](int v){
        widthPx=v;
        if(tool==int(Visnip::AnnotationType::Mosaic))updateToolCursor();
        less->setEnabled(v>size->minimum());
        more->setEnabled(v<size->maximum());
    });
    styleDivider=new QFrame(stylePanel);
    styleDivider->setObjectName("divider");
    auto swatch=[&](QString name,QColor color){
        auto *b=button(name,[this,color]{selectInk(color);},{},&colorItems);
        b->setCheckable(true);
        b->setProperty("ink",color);
        describe(b,name,{},color);
    };
    swatch("蓝色","#10afff");swatch("绿色","#91d300");swatch("黄色","#ffc400");
    swatch("黑色","#414442");swatch("白色","#ffffff");swatch("红色","#ff544e");
    button("标注颜色",[this]{
        const auto c=QColorDialog::getColor(ink,this,"选择颜色",QColorDialog::DontUseNativeDialog);
        if(c.isValid())selectInk(c);
        activateWindow();setFocus();
    },{},&colorItems)->setToolTip("自定义颜色");
    selectInk(ink);
}

void Capture::selectInk(QColor color){
    ink=color;
    for(auto *w:colorItems){
        auto *b=static_cast<QToolButton*>(w);
        if(b->isCheckable())b->setChecked(b->property("ink").value<QColor>()==ink);
        else b->setIcon(glyph("标注颜色",ink));
    }
}

void Capture::layoutBar(int availableWidth,qreal scale){
    // Wrap between annotation controls and actions on narrow displays.
    const int margin=7;
    const bool wrap=availableWidth<34*15+2*margin;
    const int unit=qMin(qRound(42*scale),(availableWidth-2*margin)/(wrap?9:15));
    int x=margin,y=margin,right=0;
    for(auto *w:barItems){
        if(w->objectName()=="divider"){
            bool split=wrap && barItems.value(barItems.indexOf(w)+1)==undoButton;
            w->setVisible(!split);
            if(split){x=margin;y+=unit+3;continue;}
            w->setGeometry(x+unit/8,y+unit/5,1,unit*3/5);
            x+=unit/4;
        }else if(auto *b=qobject_cast<QToolButton*>(w)){
            const bool small=b->objectName().endsWith("选项");
            int width=small?unit/2:unit;
            int icon=small?unit/3:qRound(unit*.55);
            b->setIconSize({icon,icon});
            b->setGeometry(x+1,y+1,width-2,unit-2);
            x+=width;
        }
        right=qMax(right,x);
    }
    bar->resize(right+margin,y+unit+margin);
    const bool colors=tool!=int(Visnip::AnnotationType::Mosaic);
    const bool split=colors && availableWidth<30*13+2*margin;
    const int cell=qMin(qRound(36*scale),(availableWidth-2*margin)/(split?7:colors?13:6));
    x=y=right=margin;
    auto place=[&](QWidget *w){
        if(auto *b=qobject_cast<QToolButton*>(w)){
            const bool step=b->objectName().endsWith("线宽");
            const int width=step?cell*2/3:cell;
            const int icon=qRound(cell*(step?.5:.75));
            b->setIconSize({icon,icon});
            b->setGeometry(x+1,y+1,width-2,cell-2);
            x+=width;
        }else{
            int h=qMax(26,cell*3/4);
            auto css=QString("QSpinBox,QLineEdit{font-size:%1px;}").arg(qMax(14,cell/3));
            if(w->styleSheet()!=css)w->setStyleSheet(css);
            w->setGeometry(x,y+(cell-h)/2,cell,h);
            x+=cell;
        }
        right=qMax(right,x);
    };
    for(auto *w:sizeItems)place(w);
    styleDivider->setVisible(colors && !split);
    if(split){x=margin;y+=cell+3;}
    else if(colors){
        styleDivider->setGeometry(x+cell/6,y+cell/5,1,cell*3/5);
        x+=cell/3;
    }
    for(auto *w:colorItems){
        w->setVisible(colors);
        if(colors)place(w);
    }
    stylePanel->resize(right+margin,y+cell+margin);
}

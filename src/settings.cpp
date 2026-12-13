#include "settings.h"
#include "general.h"
#include "pet.h"
#include "launcher.h"
#include <QCoreApplication>
#include <QStackedWidget>
#include <QLabel>
#include <QBoxLayout>
#include <QFormLayout>
#include "toolbox_combo.h"
#include <QKeySequenceEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QListWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QSpinBox>
#include <QPainter>
#include <QMouseEvent>
#include <QStyledItemDelegate>
#include <QStyleOptionSpinBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QRegularExpression>
#include <QResizeEvent>

namespace {
constexpr QSize designSize(930,590);
constexpr int navWidth=166;

// Always start from the original pixel values, including after a maximize/restore cycle.
QString scaledSheet(const QString &original,double factor){
    if(factor==1)return original;
    static const QRegularExpression pixels(R"((\d+)px\b)");
    QString sheet;
    qsizetype start=0;
    auto matches=pixels.globalMatch(original);
    while(matches.hasNext()){
        const auto match=matches.next();
        sheet+=original.mid(start,match.capturedStart()-start);
        sheet+=QString::number(qRound(match.captured(1).toInt()*factor))+"px";
        start=match.capturedEnd();
    }
    return sheet+original.mid(start);
}

class SkipRunningDelegate final:public QStyledItemDelegate {
    int extent=18;
    QRect indicator(const QRect &cell)const{
        return QStyle::alignedRect(Qt::LeftToRight,Qt::AlignCenter,{extent,extent},cell);
    }
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void setScale(double factor){extent=qRound(18*factor);}
    void paint(QPainter *painter,const QStyleOptionViewItem &option,const QModelIndex &index) const override{
        auto background=option;
        initStyleOption(&background,index);
        background.features.setFlag(QStyleOptionViewItem::HasCheckIndicator,false);
        option.widget->style()->drawControl(QStyle::CE_ItemViewItem,&background,painter,option.widget);
        const bool checked=background.checkState==Qt::Checked;
        const QRect box=indicator(option.rect);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->translate(box.topLeft());
        painter->scale(extent/18.,extent/18.);
        painter->setPen(QColor(checked?"#17745e":"#a6c2b6"));
        painter->setBrush(checked?QColor("#17745e"):QColor(Qt::white));
        painter->drawRoundedRect(QRectF(0.5,0.5,17,17),4,4);
        if(checked){
            painter->setPen(QPen(Qt::white,2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            painter->drawPolyline(QPolygonF{{4.5,9},{8,12.5},{13.5,5.5}});
        }
        painter->restore();
    }
    bool editorEvent(QEvent *event,QAbstractItemModel *model,const QStyleOptionViewItem &option,
                     const QModelIndex &index) override{
        if(event->type()==QEvent::MouseButtonPress)return false;
        if(event->type()!=QEvent::MouseButtonRelease && event->type()!=QEvent::MouseButtonDblClick)
            return QStyledItemDelegate::editorEvent(event,model,option,index);
        const auto *mouse=static_cast<QMouseEvent*>(event);
        if(mouse->button()!=Qt::LeftButton || !indicator(option.rect).contains(mouse->pos()) ||
           !index.flags().testFlags(Qt::ItemIsEnabled|Qt::ItemIsUserCheckable))return false;
        if(event->type()!=QEvent::MouseButtonRelease)return true;
        const auto state=index.data(Qt::CheckStateRole).toInt()==Qt::Checked?Qt::Unchecked:Qt::Checked;
        return model->setData(index,state,Qt::CheckStateRole);
    }
};

class SceneDelay final:public QSpinBox {
public:
    explicit SceneDelay(int delay){
        setObjectName("sceneDelay");
        setRange(0,600000);setSingleStep(100);setValue(delay);
        setAlignment(Qt::AlignCenter);
    }
protected:
    void paintEvent(QPaintEvent *event) override{
        QSpinBox::paintEvent(event);
        QStyleOptionSpinBox option;
        initStyleOption(&option);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        for(auto button:{QStyle::SC_SpinBoxUp,QStyle::SC_SpinBoxDown}){
            const auto bounds=style()->subControlRect(QStyle::CC_SpinBox,&option,button,this);
            const auto center=QRectF(bounds).center();
            const bool up=button==QStyle::SC_SpinBoxUp;
            const bool enabled=option.stepEnabled.testFlag(up?StepUpEnabled:StepDownEnabled);
            const QColor color=enabled?"#54736b":"#b8cec4";
            painter.save();
            painter.translate(center);
            painter.scale(bounds.width()/18.,bounds.width()/18.);
            painter.setPen(QPen(color,1.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            const qreal offset=up?1.5:-1.5;
            painter.drawPolyline(QPolygonF{{-3,offset},{0,-offset},{3,offset}});
            painter.restore();
        }
    }
};

QPushButton *button(QString text,auto fn,bool primary=false){
    auto *b=new QPushButton(text);
    b->setObjectName(text);b->setCursor(Qt::PointingHandCursor);
    b->setProperty("primary",primary);
    QObject::connect(b,&QPushButton::clicked,b,fn);
    return b;
}
QLabel *label(QString text,bool title=false){
    auto l=new QLabel(text);
    l->setStyleSheet(title?"font-size:22px;font-weight:bold;color:#163d37;":"color:#54736b;font-size:13px;");
    return l;
}
QVBoxLayout *page(QStackedWidget *stack,QString title,QString subtitle){
    auto w=new QWidget;
    stack->addWidget(w);
    auto l=new QVBoxLayout(w);
    l->setContentsMargins(0,0,0,0);l->setSpacing(12);
    l->addWidget(label(title,true));l->addWidget(label(subtitle));l->addSpacing(6);
    return l;
}
QKeySequenceEdit *shortcut(){
    auto key=new QKeySequenceEdit;
    key->setMaximumSequenceLength(1);
    key->setClearButtonEnabled(true);
    return key;
}
void showShortcut(QKeySequenceEdit *edit,const QString &sequence){
    edit->setKeySequence(QKeySequence(sequence,QKeySequence::PortableText));
    edit->findChild<QLineEdit*>()->setPlaceholderText("按下快捷键");
}
QString textKey(QKeySequenceEdit *field){return field->keySequence().toString(QKeySequence::PortableText);}
}

Settings::Settings(){
    setWindowTitle("糯米  ·  工具箱");
    setWindowIcon(QIcon(catPortrait()));
    resize(designSize);setMinimumSize(840,530);
    content=new QWidget(this);
    content->setStyleSheet(R"(
        QWidget{font:14px 'Microsoft YaHei UI';color:#213d39;}
        QStackedWidget,Settings{background:#fcfdfb;}
        QFrame#side{background:#e9f4ed;border-radius:18px;}
        QListWidget,QTableWidget,QLineEdit,QSpinBox,QComboBox,QKeySequenceEdit{
          background:white;border:1px solid #d7e4df;border-radius:7px;padding:6px;selection-background-color:#19745d;}
        QLineEdit:focus,QComboBox:focus{border-color:#219176;}
        /* Use list rows instead of Fusion's DPI-scaled menu text. */
        QComboBox{combobox-popup:0;}
        QComboBox::drop-down{border:none;width:24px;}
        QComboBox::down-arrow{image:none;width:0px;height:0px;}
        QComboBox QAbstractItemView{
          background:#fcfdfb;color:#213d39;border:1px solid #bdd5ca;outline:none;
          selection-background-color:#d6ede2;selection-color:#105341;}
        QComboBox QAbstractItemView::item{background:#fcfdfb;min-height:36px;padding:0px 12px;}
        QComboBox QAbstractItemView::item:selected{background:#d6ede2;color:#105341;}
        QKeySequenceEdit{padding:0px;}
        QTableWidget{padding:0px;outline:none;}
        QSpinBox#sceneDelay{margin:5px 0;padding:0 0 0 18px;border-radius:6px;}
        QSpinBox#sceneDelay:hover{border-color:#8ac5ac;}
        QSpinBox#sceneDelay:focus{border-color:#219176;}
        QSpinBox#sceneDelay::up-button,QSpinBox#sceneDelay::down-button{
          subcontrol-origin:padding;width:18px;border:none;}
        QSpinBox#sceneDelay::up-button{subcontrol-position:top right;}
        QSpinBox#sceneDelay::down-button{subcontrol-position:bottom right;}
        QTableWidget QHeaderView{background:#f5f9f7;}
        QTableWidget QHeaderView::section,QTableWidget QTableCornerButton::section{
          background:#eff5f2;border:none;padding:9px;color:#57716b;}
        QTableWidget QHeaderView::section:vertical{background:#f5f9f7;color:#69857b;}
        QTableWidget::item{background:white;padding:0 6px;}
        QTableWidget::item:hover:!selected{background:#f1f9f5;}
        QTableWidget::item:selected{background:#def5e8;color:#145f4a;}
        QListWidget::item{border-radius:7px;padding:7px;}
        QListWidget::item:selected{background:#d6ede2;color:#136049;}
        QListWidget#nav{background:transparent;border:none;outline:none;}
        QListWidget#nav::item{padding:12px 13px;margin:3px 0;}
        QListWidget#nav::item:selected{background:#fff;color:#13674c;font-weight:bold;}
        QPushButton{background:#fff;border:1px solid #d6e5df;border-radius:8px;padding:8px 13px;}
        QPushButton:hover{background:#eaf6ee;border-color:#8ac5ac;}
        QPushButton[primary=true]{background:#17745e;border-color:#17745e;color:white;font-weight:bold;}
        QPushButton[primary=true]:hover{background:#105341;}
        QPushButton:disabled{color:#93a09c;background:#eef4ef;}
        QCheckBox{spacing:8px;}
        QAbstractItemView::indicator,QCheckBox::indicator{width:17px;height:17px;}
    )");
    QPalette pal=palette();pal.setColor(QPalette::Window,QColor("#fcfdfb"));setPalette(pal);
    auto layout=new QHBoxLayout(content);
    layout->setSizeConstraint(QLayout::SetNoConstraint);
    layout->setContentsMargins(14,14,26,14);layout->setSpacing(26);
    side=new QFrame;side->setObjectName("side");side->setFixedWidth(navWidth);layout->addWidget(side);
    auto left=new QVBoxLayout(side);left->setContentsMargins(10,14,10,16);
    auto icon=new QLabel;icon->setPixmap(catPortrait(82));icon->setAlignment(Qt::AlignCenter);
    left->addWidget(icon);auto brand=label("糯米",true);brand->setAlignment(Qt::AlignCenter);left->addWidget(brand);
    left->addSpacing(14);
    nav=new QListWidget;nav->setObjectName("nav");nav->addItems({"  启动场景","  桌宠与菜单","  截图与隐私","  设置"});
    left->addWidget(nav,1);
    // Windows VERSIONINFO includes a fourth, reserved component.
    const auto version=QCoreApplication::applicationVersion().section('.',0,2);
    auto offline=label("●  本机运行    "+version);offline->setAlignment(Qt::AlignCenter);left->addWidget(offline);
    auto right=new QVBoxLayout;right->setContentsMargins(0,12,0,10);right->setSpacing(14);layout->addLayout(right,1);
    pages=new QStackedWidget;right->addWidget(pages,1);
    buildScenes();buildPet();buildPrivacy();
    general=new GeneralPage;
    pages->addWidget(general);
    connect(nav,&QListWidget::currentRowChanged,this,[this](int i){
        readScene();refreshActions();pages->setCurrentIndex(i);
    });
    auto foot=new QHBoxLayout;right->addLayout(foot);
    hint=label("");hint->setWordWrap(true);hint->setStyleSheet("color:#ae482e");foot->addWidget(hint,1);
    foot->addWidget(button("取消",[this]{hide();}));
    foot->addWidget(button("保存设置",[this]{
        if(!general->hasDirectory()){nav->setCurrentRow(3);hint->setText("请选择保存位置，或点击「恢复默认位置」。");return;}
        auto p=value();
        if(p.ring.isEmpty() || p.ring.size()>8){hint->setText("环形菜单请勾选 1 至 8 项");return;}
        if(commit){auto error=commit(p);if(!error.isEmpty()){hint->setText(error);return;}}
        hide();
    },true));
    trackLayout(layout);
    trackLayout(left);
    trackLayout(general->widget()->layout());
    for(int i=0;i<pages->count();++i)
        if(pages->widget(i)!=general)trackLayout(pages->widget(i)->layout());
    scaleMetrics<<[this,icon](double factor){
        icon->setPixmap(catPortrait(qRound(82*factor)));
        general->scaleFields(factor);
    };
    auto trackStyle=[this](QWidget *widget){
        auto original=widget->styleSheet();
        // Header minimum section sizes depend on the current font. Set fonts before row heights.
        if(original.contains("px"))
            scaleMetrics.prepend([widget,original](double factor){widget->setStyleSheet(scaledSheet(original,factor));});
    };
    trackStyle(content);
    trackStyle(general);
    for(auto label:content->findChildren<QLabel*>())trackStyle(label);
}

// Record only our own layout tree. Native editors and popups manage their private layouts.
void Settings::trackLayout(QLayout *layout){
    const auto margins=layout->contentsMargins();
    const int spacing=layout->spacing();
    scaleMetrics<<[layout,margins,spacing](double factor){
        layout->setContentsMargins(margins*factor);
        if(spacing>=0)layout->setSpacing(qRound(spacing*factor));
        layout->invalidate();
    };
    for(int i=0;i<layout->count();++i){
        auto item=layout->itemAt(i);
        if(auto nested=item->layout())trackLayout(nested);
        if(auto spacer=item->spacerItem()){
            const auto size=spacer->sizeHint();
            if(size.isNull())continue;
            const auto policy=spacer->sizePolicy();
            scaleMetrics<<[spacer,size,policy](double factor){
                auto scaled=size*factor;
                spacer->changeSize(scaled.width(),scaled.height(),policy.horizontalPolicy(),policy.verticalPolicy());
            };
        }
    }
}

void Settings::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    const auto available=event->size();
    const double fit=qMin(double(available.width())/designSize.width(),
                          double(available.height())/designSize.height());
    // Ignore sub-percent changes while dragging. Small windows retain their scrollable layout.
    const int percent=qBound(100,qRound(fit*100),300);
    if(percent!=scalePercent){
        scalePercent=percent;
        for(const auto &apply:scaleMetrics)apply(percent/100.);
    }
    // Scale the controls uniformly, but give the layout all available space.
    // Keep navigation near its design share without making it too wide on ultrawide screens.
    const double scale=percent/100.;
    const double widthRatio=double(available.width())/designSize.width();
    side->setFixedWidth(qRound(navWidth*qBound(scale,widthRatio,1.4*scale)));
    content->setGeometry(rect());
}
void Settings::buildScenes(){
    auto l=page(pages,"启动场景","每个场景可独立绑定快捷键。按表格顺序启动，延迟从上一项发出后计算。");
    auto row=new QHBoxLayout;l->addLayout(row);
    groups=new ToolboxCombo;groups->setObjectName("启动场景列表");row->addWidget(groups,1);
    connect(groups,&QComboBox::currentIndexChanged,this,[this](int i){if(!loading){readScene();loadScene(i);}});
    row->addWidget(button("新建场景",[this]{
        readScene();int n=draft.scenes.size()+1;
        while(groups->findText("场景 "+QString::number(n))>=0)n++;
        Scene s{"场景 "+QString::number(n),{},{}};
        draft.scenes<<s;loading=true;groups->addItem(s.name);groups->setCurrentIndex(groups->count()-1);
        loading=false;loadScene(groups->currentIndex());name->selectAll();name->setFocus();
    },true));
    row->addWidget(button("移除场景",[this]{
        if(current<0)return;
        loading=true;draft.scenes.removeAt(current);groups->removeItem(current);loading=false;
        loadScene(groups->currentIndex());
    }));
    auto info=new QHBoxLayout;l->addLayout(info);
    name=new QLineEdit;name->setObjectName("场景名称");name->setPlaceholderText("先新建一个场景");
    info->addWidget(name,2);info->addWidget(label("快捷键"));sceneKey=shortcut();info->addWidget(sceneKey,1);
    connect(name,&QLineEdit::textEdited,this,[this](QString v){groups->setItemText(current,v);});
    table=new QTableWidget(0,4);
    auto skip=new SkipRunningDelegate(table);
    table->setItemDelegateForColumn(3,skip);
    table->setHorizontalHeaderLabels({"程序或文件夹","启动参数","延迟 / 毫秒","跳过已运行"});
    auto head=table->horizontalHeader();head->setSectionResizeMode(0,QHeaderView::Stretch);
    auto sizeTable=[this,skip](double factor){
        table->setColumnWidth(1,qRound(148*factor));
        table->setColumnWidth(2,qRound(112*factor));
        table->setColumnWidth(3,qRound(103*factor));
        table->verticalHeader()->setDefaultSectionSize(qRound(40*factor));
        skip->setScale(factor);
    };
    sizeTable(1);
    scaleMetrics<<sizeTable;
    table->setMouseTracking(true);
    table->setShowGrid(false);table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setToolTip("单击行号选中，双击路径或参数进行编辑。带空格的参数请用英文双引号包围。");
    l->addWidget(table,1);
    auto ops=new QHBoxLayout;l->addLayout(ops);
    auto ensure=[this]{if(current<0)findChild<QPushButton*>("新建场景")->click();};
    ops->addWidget(button("＋ 软件",[this,ensure]{
        auto paths=QFileDialog::getOpenFileNames(this,"选择一个或多个程序",{},"应用程序 (*.exe)");
        if(!paths.isEmpty())ensure();
        for(auto &path:paths)addTask({path,{},0,true});
    }));
    ops->addWidget(button("＋ 文件夹",[this,ensure]{
        auto folder=QFileDialog::getExistingDirectory(this,"选择目录");
        if(!folder.isEmpty()){ensure();addTask({folder,{},0,false});}
    }));
    for(int direction:{-1,1})ops->addWidget(button(direction<0?"上移":"下移",[this,direction]{
        int a=table->currentRow(),b=a+direction;
        if(a<0||b<0||b>=table->rowCount())return;
        readScene();draft.scenes[current].items.swapItemsAt(a,b);loadScene(current);table->selectRow(b);
    }));
    ops->addWidget(button("移除",[this]{table->removeRow(table->currentRow());}));
    ops->addStretch();
    ops->addWidget(button("启动本组",[this]{
        readScene();
        if(current<0 || draft.scenes[current].items.isEmpty()){hint->setText("请先添加软件或文件夹");return;}
        if(run)run(draft.scenes[current]);
    }));
    l->addWidget(label("双击修改路径或参数，选中行可调整顺序。文件夹不使用参数和进程检测。"));
}
void Settings::addTask(Task t){
    int row=table->rowCount();table->insertRow(row);
    auto path=new QTableWidgetItem(t.path);path->setToolTip(t.path);table->setItem(row,0,path);
    table->setItem(row,1,new QTableWidgetItem(t.args));
    table->setCellWidget(row,2,new SceneDelay(t.delay));
    auto skip=new QTableWidgetItem;skip->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable|Qt::ItemIsUserCheckable);
    skip->setCheckState(t.skip?Qt::Checked:Qt::Unchecked);table->setItem(row,3,skip);
}
void Settings::loadScene(int index){
    current=index;table->setRowCount(0);
    bool valid=current>=0;
    Scene s=valid?draft.scenes.at(current):Scene{};
    name->setText(s.name);showShortcut(sceneKey,s.key);
    name->setEnabled(valid);sceneKey->setEnabled(valid);
    for(auto &item:s.items)addTask(item);
}
void Settings::readScene(){
    if(current<0||loading)return;
    Scene s{name->text().trimmed(),textKey(sceneKey),{}};
    for(int i=0;i<table->rowCount();i++){
        s.items.append(Task{table->item(i,0)->text().trimmed(),table->item(i,1)->text(),
            qobject_cast<QSpinBox*>(table->cellWidget(i,2))->value(),table->item(i,3)->checkState()==Qt::Checked});
    }
    QString before="scene:"+draft.scenes[current].name,after="scene:"+s.name;
    if(before!=after){
        for(int i=0;i<ring->count();i++)if(ring->item(i)->data(Qt::UserRole)==before)
            ring->item(i)->setData(Qt::UserRole,after);
        int j=dbl->findData(before);if(j>=0)dbl->setItemData(j,after);
    }
    draft.scenes[current]=s;
    groups->setItemText(current,s.name);
}
void Settings::buildPet(){
    auto l=page(pages,"桌宠与菜单","单击打开环形菜单，双击执行常用操作。按住拖动小猫，右键管理工具。");
    auto form=new QFormLayout;l->addLayout(form);
    energy=new ToolboxCombo;energy->addItems({"安静 · 原地待机","陪伴 · 偶尔走动","活泼 · 经常走动"});
    form->addRow("活跃程度  ",energy);dbl=new ToolboxCombo;form->addRow("双击动作  ",dbl);
    auto custom=new QHBoxLayout;skin=new QLineEdit;skin->setReadOnly(true);skin->setPlaceholderText("默认 · 糯米小猫");
    custom->addWidget(skin,1);
    custom->addWidget(button("选择皮肤",[this]{
        auto f=QFileDialog::getOpenFileName(this,"本地透明图片",{},"图片 (*.png *.jpg *.bmp)");
        if(!f.isEmpty())skin->setText(f);
    }));
    custom->addWidget(button("恢复默认",[this]{skin->clear();}));form->addRow("本地皮肤  ",custom);
    auto docking=new QHBoxLayout;l->addLayout(docking);
    auto option=[docking](QString text){
        auto box=new QCheckBox(text);box->setObjectName(text);docking->addWidget(box);return box;
    };
    autoDock=option("自动贴边收起");
    peekOnHover=option("鼠标靠近时探头");
    rememberDock=option("记住上次贴边位置");
    for(auto box:{peekOnHover,rememberDock})
        connect(autoDock,&QCheckBox::toggled,box,&QWidget::setEnabled);
    docking->addStretch();
    docking->addWidget(button("恢复桌宠位置",[this]{if(resetPet)resetPet();}));
    l->addWidget(label("环形菜单  ·  勾选 1 至 8 项，拖动调整顺时针顺序。可将常用场景直接放入菜单。"));
    ring=new QListWidget;ring->setDragDropMode(QAbstractItemView::InternalMove);ring->setDefaultDropAction(Qt::MoveAction);
    l->addWidget(ring,1);
}
void Settings::refreshActions(){
    QStringList enabled;
    for(int i=0;i<ring->count();i++)if(ring->item(i)->checkState()==Qt::Checked)
        enabled<<ring->item(i)->data(Qt::UserRole).toString();
    auto selected=dbl->currentData().toString();
    ring->clear();dbl->clear();
    auto all=::actions(draft);
    for(auto &id:all)dbl->addItem(actionName(id),id);
    dbl->setCurrentIndex(qMax(0,dbl->findData(selected)));
    QStringList order=enabled+all;order.removeDuplicates();
    for(auto &id:order)if(all.contains(id)){
        auto it=new QListWidgetItem(actionName(id),ring);
        it->setData(Qt::UserRole,id);it->setCheckState(enabled.contains(id)?Qt::Checked:Qt::Unchecked);
        it->setFlags(it->flags()&~Qt::ItemIsDropEnabled);
    }
}
void Settings::buildPrivacy(){
    auto l=page(pages,"截图与隐私","点进输入框，直接按下新的快捷键。清空后可从桌宠或托盘使用工具。");
    auto form=new QFormLayout;l->addLayout(form);captureKey=shortcut();pinKey=shortcut();
    form->addRow("框选截图  ",captureKey);form->addRow("粘贴为置顶图  ",pinKey);
    l->addWidget(label("框选后可标注、长截图、保存或置顶。回车复制，Esc 取消，Ctrl + Z 撤销。"));
    l->addSpacing(14);
    smartSelect=new QCheckBox("智能选区　滚轮切换范围，按住 Shift 自由框选");
    magnifier=new QCheckBox("像素放大镜　方向键微调，框选前按 Ctrl+C 复制色值");
    smartSelect->setObjectName("智能选区");magnifier->setObjectName("像素放大镜");
    l->addWidget(smartSelect);l->addWidget(magnifier);l->addSpacing(10);
    history=new QCheckBox("在本机保留最近 20 张已完成的截图");l->addWidget(history);
    auto summary=label("默认关闭。复制时请求 Windows 排除剪贴板历史和云同步。关闭历史不会删除旧图片。");
    summary->setWordWrap(true);l->addWidget(summary);
    l->addWidget(button("清空本机截图历史",[this]{
        if(clearHistory && QMessageBox::question(this,"清空历史","只删除糯米记录的历史，不影响手动另存的文件。确定清空？")==QMessageBox::Yes)
            clearHistory();
    }),0,Qt::AlignLeft);
    l->addStretch();l->addWidget(label("不联网、不自动更新。场景配置仅保存在当前 Windows 用户的本地目录。"));
}
void Settings::openPage(Profile p,int index){
    draft=std::move(p);loading=true;hint->clear();
    general->load(draft.general);
    groups->clear();for(auto &s:draft.scenes)groups->addItem(s.name);
    loadScene(groups->currentIndex());
    energy->setCurrentIndex(draft.energy);skin->setText(draft.skin);
    autoDock->setChecked(draft.autoDock);
    peekOnHover->setChecked(draft.peekOnHover);rememberDock->setChecked(draft.rememberDock);
    peekOnHover->setEnabled(draft.autoDock);rememberDock->setEnabled(draft.autoDock);
    showShortcut(captureKey,draft.captureKey);showShortcut(pinKey,draft.pinKey);
    smartSelect->setChecked(draft.smartSelect);magnifier->setChecked(draft.magnifier);
    history->setChecked(draft.history);ring->clear();
    for(auto &id:draft.ring){auto item=new QListWidgetItem(actionName(id),ring);item->setData(Qt::UserRole,id);item->setCheckState(Qt::Checked);}
    dbl->clear();dbl->addItem("",draft.doubleClick);refreshActions();
    nav->setCurrentRow(index);loading=false;
    show();raise();activateWindow();
}
Profile Settings::value(){
    readScene();refreshActions();
    draft.general=general->value();
    draft.ring.clear();
    for(int i=0;i<ring->count();i++)if(ring->item(i)->checkState()==Qt::Checked)
        draft.ring<<ring->item(i)->data(Qt::UserRole).toString();
    draft.doubleClick=dbl->currentData().toString();
    draft.smartSelect=smartSelect->isChecked();draft.magnifier=magnifier->isChecked();
    draft.skin=skin->text();draft.energy=energy->currentIndex();draft.history=history->isChecked();
    draft.autoDock=autoDock->isChecked();draft.peekOnHover=peekOnHover->isChecked();
    draft.rememberDock=rememberDock->isChecked();
    draft.captureKey=textKey(captureKey);draft.pinKey=textKey(pinKey);
    return draft;
}

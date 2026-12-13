#include "general.h"
#include "launcher.h"
#include <QCheckBox>
#include "toolbox_combo.h"
#include <QCoreApplication>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <algorithm>

bool syncedDirectory(QString path){
    path=QDir::cleanPath(QDir::fromNativeSeparators(path)).toLower()+"/";
    for(auto key:{"OneDrive","OneDriveCommercial","OneDriveConsumer"}){
        auto root=QDir::fromNativeSeparators(qEnvironmentVariable(key)).toLower();
        if(!root.isEmpty() && path.startsWith(QDir::cleanPath(root)+"/"))return true;
    }
    for(auto part:path.split('/'))
        if(part=="onedrive" || part.startsWith("onedrive - ") || part=="dropbox" ||
           part=="iclouddrive" || part=="google drive")return true;
    return false;
}
QString defaultPictures(){
    auto path=QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if(!localPath(path) || syncedDirectory(path) ||
       std::any_of(path.cbegin(),path.cend(),[](QChar c){return c.unicode()>127;}))
        path=QDir::homePath()+"/Pictures";
    return QDir(path).filePath("MochiScreenshots");
}
bool openLocalDirectory(const QString &path){
    if(!localPath(path) || !QFileInfo(path).isDir() || !localPath(QFileInfo(path).canonicalFilePath()))return false;
    return QProcess::startDetached(qEnvironmentVariable("SystemRoot")+"/explorer.exe",
                                   {QDir::toNativeSeparators(path)});
}

GeneralPage::GeneralPage(){
    setObjectName("常规设置");setWidgetResizable(true);setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setStyleSheet(R"(
        QScrollArea#常规设置, QWidget#generalBody{background:#fcfdfb;}
        QScrollBar:vertical{background:transparent;width:8px;margin:0;}
        QScrollBar::handle:vertical{background:#d0e3da;border-radius:4px;min-height:30px;}
        QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}
        QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}
    )");
    auto body=new QWidget;body->setObjectName("generalBody");
    auto l=new QVBoxLayout(body);l->setContentsMargins(0,0,14,4);l->setSpacing(11);
    l->setSizeConstraint(QLayout::SetMinAndMaxSize);
    auto row=[l]{
        auto r=new QHBoxLayout;l->addLayout(r);r->setSpacing(10);return r;
    };
    auto field=[this,row](QString text){
        auto r=row();auto label=new QLabel(text);fieldLabels<<label;r->addWidget(label);return r;
    };
    auto section=[l](QString name){
        auto divider=new QFrame;divider->setFixedHeight(1);divider->setStyleSheet("background:#deebe5");
        l->addWidget(divider);
        auto title=new QLabel(name);title->setStyleSheet("font-weight:bold;color:#16634e;font-size:16px;");
        l->addWidget(title);
    };
    auto check=[](QString text){
        auto b=new QCheckBox(text);b->setObjectName(text);return b;
    };
    auto button=[this](QString text,auto fn){
        auto b=new QPushButton(text);b->setObjectName(text);b->setCursor(Qt::PointingHandCursor);
        connect(b,&QPushButton::clicked,this,fn);return b;
    };
    auto title=new QLabel("设置");title->setStyleSheet("font-size:22px;font-weight:bold;color:#163d37;");
    l->addWidget(title);
    section("常规");
    auto startup=row();
    startup->addWidget(login=check("开机自动启动"));
    startup->addSpacing(12);startup->addWidget(hidden=check("启动时隐藏桌宠"));startup->addStretch();
    section("截图保存");
    auto path=field("保存位置");
    directory=new QLineEdit;directory->setObjectName("保存位置");path->addWidget(directory,1);
    path->addWidget(button("浏览",[this]{
        auto folder=QFileDialog::getExistingDirectory(this,"选择本地保存位置",
            localPath(directory->text())?directory->text():defaultPictures());
        if(!folder.isEmpty())directory->setText(QDir::toNativeSeparators(folder));
    }));
    warning=new QLabel;warning->setObjectName("路径提示");warning->setStyleSheet("color:#a24c21;font-size:13px;");warning->setWordWrap(true);
    l->addWidget(warning);
    connect(directory,&QLineEdit::textChanged,this,[this](QString text){
        directory->setToolTip(text);
        warning->setText(!localPath(text)?"请选择本地磁盘上的文件夹。":
                         syncedDirectory(text)?"此文件夹可能自动同步到云端，建议改用其他本地目录。":"");
        warning->setVisible(!warning->text().isEmpty());
    });
    auto paths=row();paths->setContentsMargins(84,0,0,0);
    paths->addWidget(button("打开文件夹",[this]{
        auto path=QDir::fromNativeSeparators(directory->text().trimmed());
        if(!openLocalDirectory(path))QMessageBox::information(this,"打开文件夹","目录尚未创建或不可用。请先保存设置或选择已有的本地目录。");
    }));
    paths->addWidget(button("恢复默认位置",[this]{directory->setText(QDir::toNativeSeparators(defaultPictures()));}));
    paths->addStretch();
    auto options=field("保存方式");
    mode=new ToolboxCombo;mode->setObjectName("保存方式");
    mode->addItems({"每次询问保存位置","直接保存","自动保存 · 含复制和贴图"});options->addWidget(mode,2);
    options->addSpacing(8);options->addWidget(new QLabel("图片格式"));
    format=new ToolboxCombo;format->setObjectName("图片格式");format->addItems({"PNG","JPG","BMP"});
    options->addWidget(format,1);
    auto jpg=row();auto qualityLabel=new QLabel("JPG 质量");fieldLabels<<qualityLabel;jpg->addWidget(qualityLabel);
    quality=new QSpinBox;quality->setObjectName("JPG 质量");quality->setRange(1,100);quality->setSuffix(" %");
    jpg->addWidget(quality);jpg->addStretch();
    auto names=field("文件名前缀");
    prefix=new QLineEdit;prefix->setObjectName("文件名前缀");prefix->setMaxLength(80);names->addWidget(prefix,1);
    names->addWidget(dated=check("按日期分文件夹"));
    preview=new QLabel;preview->setObjectName("文件名预览");preview->setTextFormat(Qt::PlainText);
    preview->setStyleSheet("color:#54736b;font-size:13px;");preview->setWordWrap(true);
    preview->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);preview->setMargin(0);l->addWidget(preview);
    connect(format,&QComboBox::currentTextChanged,this,[this,qualityLabel](QString fmt){
        qualityLabel->setVisible(fmt=="JPG");quality->setVisible(fmt=="JPG");updatePreview();
    });
    qualityLabel->hide();quality->hide();
    connect(prefix,&QLineEdit::textChanged,this,&GeneralPage::updatePreview);
    connect(dated,&QCheckBox::toggled,this,&GeneralPage::updatePreview);
    auto feedback=row();feedback->setSpacing(22);
    feedback->addWidget(notify=check("保存成功提示"));
    feedback->addWidget(openFolder=check("保存后打开文件夹"));
    feedback->addWidget(sound=check("截图完成提示音"));feedback->addStretch();
    section("关于糯米");
    auto about=row();
    about->addWidget(new QLabel("当前版本  "+QCoreApplication::applicationVersion().section('.',0,2)));
    about->addStretch();
    about->addWidget(button("打开配置目录",[this]{
        if(!openLocalDirectory(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)))
            QMessageBox::warning(this,"打开配置目录","本机配置目录不可用。");
    }));
    about->addWidget(button("恢复本页默认设置",[this]{
        if(QMessageBox::question(this,"恢复本页默认设置","仅重置此页选项，保留其他设置和所有图片。点击「保存设置」后生效。")
            ==QMessageBox::Yes)load({});
    }));
    l->addStretch();setWidget(body);
    scaleFields(1);
}
void GeneralPage::scaleFields(double factor){
    for(auto field:fieldLabels)field->setFixedWidth(qRound(74*factor));
    preview->setIndent(qRound(84*factor));
    quality->setMinimumWidth(qRound(100*factor));
}
void GeneralPage::updatePreview(){
    const auto g=value();const auto now=QDateTime::currentDateTime();
    preview->setText("预览    "+(g.dated?now.toString("yyyy-MM-dd/"):QString{})+g.filename(now));
}
void GeneralPage::load(const General &g){
    login->setChecked(g.login);hidden->setChecked(g.hidden);
    directory->setText(QDir::toNativeSeparators(g.directory.isEmpty()?defaultPictures():g.directory));
    directory->setCursorPosition(0);
    mode->setCurrentIndex(g.mode);format->setCurrentText(g.format);quality->setValue(g.quality);
    prefix->setText(g.prefix);dated->setChecked(g.dated);notify->setChecked(g.notify);
    openFolder->setChecked(g.openFolder);sound->setChecked(g.sound);
    updatePreview();verticalScrollBar()->setValue(0);
}
bool GeneralPage::hasDirectory()const{return !directory->text().trimmed().isEmpty();}
General GeneralPage::value()const{
    General g;
    g.login=login->isChecked();g.hidden=hidden->isChecked();
    g.directory=QDir::fromNativeSeparators(directory->text().trimmed());
    if(g.directory==defaultPictures())g.directory.clear();
    g.mode=General::Mode(mode->currentIndex());g.format=format->currentText();g.quality=quality->value();
    g.prefix=prefix->text().trimmed();g.dated=dated->isChecked();g.notify=notify->isChecked();
    g.openFolder=openFolder->isChecked();g.sound=sound->isChecked();return g;
}

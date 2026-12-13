#include "pictures.h"
#include "general.h"
#include "launcher.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryFile>

namespace {
bool validPrefix(const QString &name){
    if(name.trimmed().isEmpty() || name.size()>80)return false;
    for(auto c:name)if(c.unicode()<32 || QStringLiteral("<>:\"/\\|?*").contains(c))return false;
    return name!="." && name!=".." && !name.endsWith('.');
}
QString folder(const General &g,const QDateTime &now){
    QString path=g.directory.isEmpty()?defaultPictures():g.directory;
    if(g.dated)path+="/"+now.toString("yyyy-MM-dd");
    return path;
}
bool prepare(QString path){
    path=QDir::fromNativeSeparators(path);
    if(!localPath(path) || path.mid(2).contains(':') || path.split('/').contains(".."))return false;
    // Check the nearest existing parent before creating any missing components.
    QFileInfo parent(path);
    while(!parent.exists()){
        if(parent.isSymLink() || parent.isJunction() || parent.absolutePath()==parent.absoluteFilePath())return false;
        parent.setFile(parent.absolutePath());
    }
    return parent.isDir() && localPath(parent.canonicalFilePath()) &&
           QDir().mkpath(path) && localPath(QFileInfo(path).canonicalFilePath());
}
QString writeImage(const QImage &image,const General &g,QString target,QString &error){
    const QFileInfo info(target);
    error="无法写入此目录，请检查磁盘空间和文件夹权限。";
    if(!localPath(target) || !prepare(info.absolutePath()) || info.fileName().contains(':'))return {};
    QTemporaryFile out(info.absolutePath()+"/.mochi-XXXXXX");
    if(!out.open()){error=out.errorString();return {};}
    if(!image.save(&out,g.format.toLatin1().constData(),g.format=="JPG"?g.quality:-1) || !out.flush())return {};
    out.close();
    // Publish only the complete image. An existing file always wins the race.
    for(int n=0;n<10000;n++){
        QString path=n==0?target:info.absolutePath()+"/"+info.completeBaseName()+"-"+QString::number(n)+"."+info.suffix();
        if(QFileInfo::exists(path))continue;
        if(out.rename(path)){out.setAutoRemove(false);return path;}
        if(!QFileInfo::exists(path)){error=out.errorString();break;}
    }
    return {};
}
}
QString checkPictures(const General &g){
    if(!validPrefix(g.prefix))return "请填写有效的文件名前缀，不能包含路径或特殊符号。";
    const QString path=g.directory.isEmpty()?defaultPictures():g.directory;
    if(!prepare(path))return "请选择可用的本地保存目录，不支持网络路径。";
    QTemporaryFile probe(path+"/.mochi-check-XXXXXX");
    if(!probe.open() || probe.write("1",1)!=1 || !probe.flush())return "保存目录不可写，请检查权限和剩余空间。";
    return {};
}
QString savePicture(const QImage &image,const General &g,bool ask){
    if(image.isNull())return {};
    const auto now=QDateTime::currentDateTime();
    QString dir=folder(g,now);
    QString filename=validPrefix(g.prefix)?g.filename(now):QString{};
    QString target;
    ask=ask || g.mode==General::Ask;
    bool chooseAnother=false;
    for(;;){
        QString error="保存路径或文件名不可用，请选择本地目录。";
        if(target.isEmpty() && !filename.isEmpty() && prepare(dir))
            target=QDir(dir).filePath(filename);
        if(chooseAnother || (ask && !target.isEmpty())){
            if(chooseAnother){
                if(filename.isEmpty())filename=General{}.filename(now);
                filename=QFileInfo(filename).completeBaseName()+"."+g.format.toLower();
                target=QDir::home().filePath(filename);
            }
            const auto suffix="."+g.format.toLower();
            auto chosen=QFileDialog::getSaveFileName(nullptr,"保存截图",target,
                g.format+" 图片 (*"+suffix+")",nullptr,QFileDialog::DontConfirmOverwrite);
            if(chosen.isEmpty())return {};
            target=QDir::fromNativeSeparators(chosen);
            if(syncedDirectory(QFileInfo(target).absolutePath()) &&
               QMessageBox::question(nullptr,"检查保存位置","此目录可能自动同步到云端。仍要保存到这里吗？",
                   QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return {};
            if(!target.endsWith(suffix,Qt::CaseInsensitive))target+=suffix;
            ask=chooseAnother=false;
        }
        if(!target.isEmpty()){
            auto result=writeImage(image,g,target,error);
            if(!result.isEmpty())return result;
        }
        QMessageBox msg(QMessageBox::Warning,"保存失败","截图仍在内存中。"+error);
        msg.setTextFormat(Qt::PlainText);
        msg.setInformativeText(QDir::toNativeSeparators(target.isEmpty()?dir:target));
        auto retry=msg.addButton("重试",QMessageBox::AcceptRole);
        auto other=msg.addButton("另存为",QMessageBox::ActionRole);
        msg.addButton("取消保存",QMessageBox::RejectRole);
        msg.exec();
        if(msg.clickedButton()==other)chooseAnother=true;
        else if(msg.clickedButton()!=retry)return {};
    }
}

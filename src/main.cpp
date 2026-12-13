#include "assistant.h"
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QStyle>
#include <QStyleHints>

int main(int argc,char **argv){
    // Use native screen pixels for the overlay on monitors with different scale factors.
    qputenv("QT_ENABLE_HIGHDPI_SCALING","0");
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc,argv);
    app.setApplicationName("Mochi");
    app.setOrganizationName("Nuomi");
    app.setQuitOnLastWindowClosed(false);
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setPalette(app.style()->standardPalette());
    QFont font("Microsoft YaHei UI");font.setPixelSize(14);app.setFont(font);
    app.setWindowIcon(QIcon(catPortrait()));
    if(app.arguments().contains("--check")){
        QTemporaryDir temp;
        if(!temp.isValid())return 2;
        Profile p;p.captureKey.clear();p.pinKey.clear();
        if(!p.save(temp.filePath("profile.json")))return 3;
        Assistant check(temp.path());check.start();
        QTimer::singleShot(150,&app,&QApplication::quit);
        return app.exec();
    }
    HANDLE singleton=CreateMutexW(nullptr,FALSE,L"Local\\NuomiDesktop.Mochi.1");
    if(!singleton || GetLastError()==ERROR_ALREADY_EXISTS)return 0;
    auto dir=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QSettings run(R"(HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run)",QSettings::NativeFormat);
    Assistant assistant(dir,{},&run);
    assistant.start();
    int rc=app.exec();
    CloseHandle(singleton);
    return rc;
}

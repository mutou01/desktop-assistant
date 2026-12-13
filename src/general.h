#pragma once
#include "profile.h"
#include <QScrollArea>

class QLineEdit;
class QCheckBox;
class QComboBox;
class QSpinBox;
class QLabel;
QString defaultPictures();
bool syncedDirectory(QString path);
bool openLocalDirectory(const QString &path);

class GeneralPage:public QScrollArea {
    QLineEdit *directory,*prefix;
    QComboBox *mode,*format;
    QSpinBox *quality;
    QCheckBox *login,*hidden,*dated,*notify,*openFolder,*sound;
    QLabel *preview,*warning;
    QList<QLabel*> fieldLabels;
    void updatePreview();
public:
    GeneralPage();
    void scaleFields(double factor);
    bool hasDirectory()const;
    void load(const General &g);
    General value()const;
};

#pragma once
#include "profile.h"
#include <QWidget>
#include <QLineEdit>
#include <functional>
class QComboBox;
class QCheckBox;
class QKeySequenceEdit;
class QListWidget;
class QTableWidget;
class QStackedWidget;
class QLabel;
class GeneralPage;
class Settings:public QWidget {
    QWidget *content;
    QFrame *side;
    int scalePercent=100;
    QList<std::function<void(double)>> scaleMetrics;
    void trackLayout(QLayout *layout);
    void resizeEvent(QResizeEvent *event) override;
    Profile draft;
    GeneralPage *general;
    QComboBox *groups,*energy,*dbl;
    QCheckBox *history,*smartSelect,*magnifier;
    QCheckBox *autoDock,*peekOnHover,*rememberDock;
    QLineEdit *name,*skin;
    QKeySequenceEdit *captureKey,*pinKey,*sceneKey;
    QTableWidget *table;
    QStackedWidget *pages;
    QListWidget *nav,*ring;
    QLabel *hint;
    int current=-1;
    bool loading=false;
    void loadScene(int index);
    void readScene();
    void refreshActions();
    void buildScenes();
    void buildPet();
    void buildPrivacy();
public:
    Settings();
    std::function<QString(const Profile&)> commit;
    std::function<void(Scene)> run;
    std::function<void()> clearHistory;
    std::function<void()> resetPet;
    void openPage(Profile p,int page);
    void addTask(Task item);
    Profile value();
};

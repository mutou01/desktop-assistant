#pragma once
#include "profile.h"
#include <QImage>

QString checkPictures(const General &settings);
QString savePicture(const QImage &image,const General &settings,bool ask=false);

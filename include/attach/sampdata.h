#pragma once

#include <QString>


class DffClump;

namespace samp_bones
{

QString name(int bone);
QString title(int bone);
int opposite(int bone);
int findFrame(const DffClump& clump, int bone);

}

namespace samp_animations
{

int count();
QString fullName(int index);
bool split(int index, QString& lib, QString& name);
int find(const QString& lib, const QString& name);

}
#pragma once

#include <QList>
#include <QString>


namespace Lang
{

struct LanguageInfo
{
	QString file;
	QString name;
};

QList<LanguageInfo> findLanguages();
bool load(const QString& file);
QString getText(QString key);
QString getBoneName(int boneId);
QString currentFile();
QString currentName();

}
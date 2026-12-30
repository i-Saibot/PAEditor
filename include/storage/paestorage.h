#pragma once

#include "attach/attachments.h"
#include "constants.h"

#include <QList>
#include <QString>
#include <QStringList>


struct FavoriteAnimation
{
	QString name;
	int index = constants::INVALID_ANIMATION_ID;
};

class PaeStorage
{
public:
	void setRoot(const QString& root);
	QString root() const;

	QString importDir() const;
	QString exportDir() const;
	QString resourcesDir() const;
	QString projectFile(const QString& name) const;
	QString exportFile(const QString& name) const;

	static bool isValidProjectName(const QString& name, QString* error);

	QStringList projects() const;
	bool projectExists(const QString& name) const;
	bool createProject(const QString& name, const AttachProject& project, QString* error);
	bool loadProject(const QString& name, AttachProject& project, QString* error) const;
	bool saveProject(const QString& name, const AttachProject& project) const;
	void removeFromList(const QString& name);

	bool exportProject(
		const QString& name,
		const AttachProject& project,
		const QString& skinName,
		QString* path,
		QString* error
	) const;

	QList<int> objects() const;
	void setObjects(const QList<int>& models) const;
	bool addObject(int model) const;

	QStringList colors() const;
	void setColors(const QStringList& hex) const;
	bool addColor(const QString& hex) const;

	QList<FavoriteAnimation> animations() const;
	void setAnimations(const QList<FavoriteAnimation>& list) const;
	bool addAnimation(const FavoriteAnimation& animation) const;

private:
	QString listFile() const;
	QString m_root;
};
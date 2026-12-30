#pragma once

#include <QByteArray>
#include <QQuaternion>
#include <QString>
#include <QVector>
#include <QVector3D>

struct IfpKey
{
	float time = 0.0f;
	QQuaternion rot;
	QVector3D trans;
};

struct IfpBone
{
	QString name;
	int boneId = -1;
	bool hasTrans = false;
	QVector<IfpKey> keys;

	IfpKey sample(float t) const;
};

struct IfpAnimation
{
	QString name;
	float duration = 0.0f;
	QVector<IfpBone> bones;
};

class IfpLibrary
{
public:
	bool load(const QByteArray &data, QString *error = nullptr);

	QString name;
	QVector<IfpAnimation> animations;

	int indexOf(const QString &anim) const;
};
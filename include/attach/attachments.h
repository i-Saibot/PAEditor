#pragma once

#include "sampdata.h"
#include "constants.h"

#include <QJsonObject>
#include <QMatrix4x4>
#include <QString>
#include <QVector3D>

#include <array>

struct AttachSlot
{
	bool used = false;
	int model = constants::INVALID_MODEL_ID;
	int bone = 1;
	QVector3D offset;
	QVector3D rotation;
	QVector3D scale{ 1.0f, 1.0f, 1.0f };
	quint32 color1 = 0;
	quint32 color2 = 0;
	QString note;

	bool hasModel() const { return used && model != constants::INVALID_MODEL_ID; }
	QJsonObject toPaeJson(int slotid) const;

	static AttachSlot fromPaeJson(const QJsonObject& o, int* slotid);
};

struct AttachProject
{
	std::array<AttachSlot, constants::MAX_ATTACH_SLOTS> items;
	int skin = constants::DEFAULT_SKIN;
	int animation = constants::INVALID_ANIMATION_ID;

	QJsonObject toPaeJson() const;
	static AttachProject fromPaeJson(const QJsonObject& o);

	int freeSlot() const;
	int usedCount() const;
	QString toPawn() const;
};

enum class SymmetryType
{
	X,
	Y,
	Z,
	R,
	XY,
	YZ,
	ZX
};

AttachSlot makeSymmetric(const AttachSlot& slot, SymmetryType type);
QMatrix4x4 attachLocalMatrix(const AttachSlot& slot);

QString formatPawnFloat(float v);
QString pawnLine(int index, const AttachSlot& slot, bool withNote);
bool parseAttachInput(const QString& text, AttachSlot& slot, int* slotIndex, QString* error);

QString colorToHex(quint32 argb);
bool hexToColor(const QString& hex, quint32& argb);

inline bool isValidObjectModel(int model)
{
	return (model >= constants::MIN_OBJECT_MODEL && model <= constants::MAX_OBJECT_MODEL)
		|| (model >= constants::MIN_CUSTOM_MODEL && model <= constants::MAX_CUSTOM_MODEL);
}
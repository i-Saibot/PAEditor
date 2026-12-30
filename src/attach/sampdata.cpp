#include "attach/sampdata.h"
#include "languages.h"
#include "constants.h"

#include "dffclump.h"
#include "animtable.inc"

#include <iterator>


namespace
{

struct BoneInfo
{
	const char* frame;
	int hanimId;
};

const BoneInfo NAME_BONE[constants::MAX_BONE_COUNT] =
{
	{ "Spine1",			3 },
	{ "Head",			5 },
	{ "L UpperArm",		32 },
	{ "R UpperArm",		22 },
	{ "L Hand",			34 },
	{ "R Hand",			24 },
	{ "L Thigh",		41 },
	{ "R Thigh",		51 },
	{ "L Foot",			43 },
	{ "R Foot",			53 },
	{ "R Calf",			52 },
	{ "L Calf",			42 },
	{ "L ForeArm",		33 },
	{ "R ForeArm",		23 },
	{ "L Clavicle",		31 },
	{ "R Clavicle",		21 },
	{ "Neck",			4 },
	{ "Jaw",			8 },
};

const int OPPOSITE[][2] =
{
	{ 3,	4 },
	{ 5,	6 },
	{ 7,	8 },
	{ 9,	10 },
	{ 11,	12 },
	{ 13,	14 },
	{ 15,	16 }
};

}

QString samp_bones::name(int bone)
{
	if (bone < 1 || bone > constants::MAX_BONE_COUNT)
	{
		return {};
	}
	return Lang::getBoneName(bone);
}

QString samp_bones::title(int bone)
{
	return QStringLiteral("%1 — %2").arg(bone).arg(name(bone));
}

int samp_bones::opposite(int bone)
{
	for (const auto& p : OPPOSITE)
	{
		if (p[0] == bone)
		{
			return p[1];
		}
		if (p[1] == bone)
		{
			return p[0];
		}
	}
	return bone;
}

int samp_bones::findFrame(const DffClump& clump, int bone)
{
	if (bone < 1 || bone > constants::MAX_BONE_COUNT)
	{
		return -1;
	}
	const BoneInfo& b = NAME_BONE[bone - 1];
	const QString frame = QString::fromLatin1(b.frame);

	for (int i = 0; i < clump.frames.size(); ++i)
	{
		const QString& f = clump.frames[i].name;

		if (f.compare(frame, Qt::CaseInsensitive) == 0 || f.endsWith(QLatin1Char(' ') + frame, Qt::CaseInsensitive))
		{
			return i;
		}
	}
	return clump.frameByHAnimId(b.hanimId);
}

int samp_animations::count()
{
	return int(std::size(SAMP_ANIMATIONS));
}

QString samp_animations::fullName(int index)
{
	if (index <= 0 || index >= count())
	{
		return {};
	}
	return QString::fromLatin1(SAMP_ANIMATIONS[index]);
}

bool samp_animations::split(int index, QString& lib, QString& name)
{
	const QString full = fullName(index);
	const int colon = full.indexOf(':');
	if (colon <= 0)
	{
		return false;
	}
	lib = full.left(colon);
	name = full.mid(colon + 1);
	return true;
}

int samp_animations::find(const QString& lib, const QString& name)
{
	const QString key = lib + QLatin1Char(':') + name;

	for (int i = 1; i < count(); ++i)
	{
		if (key.compare(QLatin1String(SAMP_ANIMATIONS[i]), Qt::CaseInsensitive) == 0)
		{
			return i;
		}
	}
	return constants::INVALID_ANIMATION_ID;
}
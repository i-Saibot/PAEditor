#include "attach/attachments.h"
#include "languages.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <QStringList>

#include <algorithm>


namespace
{

double cleanFloat(float v)
{
	return QString::number(double(v), 'g', 7).toDouble();
}

quint32 readColor(const QJsonValue& v)
{
	return quint32(qint64(v.toDouble()));
}

QVector3D readVector(const QJsonObject& o, const QString& prefix, double def)
{
	const auto get = [&](char axis)
		{
			return float(o[prefix + QLatin1Char(axis)].toDouble(def));
		};
	return { get('X'), get('Y'), get('Z') };
}

void writeVector(QJsonObject& o, const QString& prefix, const QVector3D& v)
{
	o[prefix + QLatin1Char('X')] = cleanFloat(v.x());
	o[prefix + QLatin1Char('Y')] = cleanFloat(v.y());
	o[prefix + QLatin1Char('Z')] = cleanFloat(v.z());
}

bool parseNumber(const QString& s, double& out)
{
	const QString t = s.trimmed();
	bool ok = false;

	if (t.startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
	{
		out = double(t.mid(2).toUInt(&ok, 16));
	}
	else
	{
		out = t.toDouble(&ok);
	}
	return ok;
}

bool fail(QString* error, const QString& message)
{
	if (error)
	{
		*error = message;
	}
	return false;
}

}

QJsonObject AttachSlot::toPaeJson(int slotid) const
{
	QJsonObject o;
	o["slotid"] = slotid;
	o["boneid"] = bone;
	o["objectid"] = model;

	writeVector(o, QStringLiteral("fOffset"), offset);
	writeVector(o, QStringLiteral("fRot"), rotation);
	writeVector(o, QStringLiteral("fScale"), scale);

	o["materialcolor1"] = qint32(color1);
	o["materialcolor2"] = qint32(color2);
	o["note"] = note.isEmpty() ? QStringLiteral("-") : note;
	return o;
}

AttachSlot AttachSlot::fromPaeJson(const QJsonObject& o, int* slotid)
{
	if (slotid)
	{
		*slotid = o["slotid"].toInt(-1);
	}
	AttachSlot s;
	s.used = true;
	s.bone = qBound(1, o["boneid"].toInt(1), constants::MAX_BONE_COUNT);
	s.model = o["objectid"].toInt(constants::INVALID_MODEL_ID);
	s.offset = readVector(o, QStringLiteral("fOffset"), 0.0);
	s.rotation = readVector(o, QStringLiteral("fRot"), 0.0);
	s.scale = readVector(o, QStringLiteral("fScale"), 1.0);
	s.color1 = readColor(o["materialcolor1"]);
	s.color2 = readColor(o["materialcolor2"]);
	s.note = o["note"].toString();

	if (s.note == QLatin1String("-"))
	{
		s.note.clear();
	}
	return s;
}

QJsonObject AttachProject::toPaeJson() const
{
	QJsonArray arr;

	for (int i = 0; i < constants::MAX_ATTACH_SLOTS; ++i)
	{
		if (items[size_t(i)].used)
		{
			arr.append(items[size_t(i)].toPaeJson(i));
		}
	}
	QJsonObject o;
	o["skinid"] = skin;
	o["animation"] = animation;
	o["attach"] = arr;
	return o;
}

AttachProject AttachProject::fromPaeJson(const QJsonObject& o)
{
	AttachProject p;
	p.skin = o["skinid"].toInt(p.skin);
	p.animation = o["animation"].toInt(constants::INVALID_ANIMATION_ID);

	const QJsonArray attach = o["attach"].toArray();

	for (const QJsonValue& v : attach)
	{
		int slot = -1;
		const AttachSlot s = AttachSlot::fromPaeJson(v.toObject(), &slot);

		if (slot >= 0 && slot < constants::MAX_ATTACH_SLOTS)
		{
			p.items[size_t(slot)] = s;
		}
	}
	return p;
}

int AttachProject::freeSlot() const
{
	for (int i = 0; i < constants::MAX_ATTACH_SLOTS; ++i)
	{
		if (!items[size_t(i)].used)
		{
			return i;
		}
	}
	return -1;
}

int AttachProject::usedCount() const
{
	return int(std::count_if(items.begin(), items.end(), [](const AttachSlot& s){ return s.used; }));
}

QString AttachProject::toPawn() const
{
	QStringList lines;

	for (int i = 0; i < constants::MAX_ATTACH_SLOTS; ++i)
	{
		if (items[size_t(i)].hasModel())
		{
			lines << pawnLine(i, items[size_t(i)], true);
		}
	}
	return lines.join('\n');
}

AttachSlot makeSymmetric(const AttachSlot& slot, SymmetryType type)
{
	AttachSlot s = slot;

	const auto flip = [&s](int axis)
		{
			s.offset[axis] = -s.offset[axis];
			s.rotation[axis] = -s.rotation[axis];
		};
	switch (type)
	{
		case SymmetryType::X:
		{
			flip(0);
			break;
		}
		case SymmetryType::Y:
		{
			flip(1);
			break;
		}
		case SymmetryType::Z:
		{
			flip(2);
			break;
		}
		case SymmetryType::R:
		{
			s.rotation = -s.rotation;
			break;
		}
		case SymmetryType::XY:
		{
			flip(0); flip(1);
			break;
		}
		case SymmetryType::YZ:
		{
			flip(1); flip(2);
			break;
		}
		case SymmetryType::ZX:
		{
			flip(2); flip(0);
			break;
		}
	}
	s.bone = samp_bones::opposite(slot.bone);
	return s;
}

QMatrix4x4 attachLocalMatrix(const AttachSlot& slot)
{
	QMatrix4x4 m;
	m.translate(slot.offset);
	m.rotate(slot.rotation.x(), 1, 0, 0);
	m.rotate(slot.rotation.y(), 0, 1, 0);
	m.rotate(slot.rotation.z(), 0, 0, 1);
	m.scale(slot.scale);
	return m;
}

QString formatPawnFloat(float v)
{
	if (qAbs(v) < 0.0000005f)
	{
		v = 0.0f;
	}
	return QString::number(double(v), 'f', 6);
}

QString pawnLine(int index, const AttachSlot& s, bool withNote)
{
	QStringList args
	{
		QString::number(index),
		QString::number(s.model),
		QString::number(s.bone)
	};
	for (const QVector3D& v : { s.offset, s.rotation, s.scale })
	{
		args << formatPawnFloat(v.x()) << formatPawnFloat(v.y()) << formatPawnFloat(v.z());
	}
	args << QStringLiteral("0x") + QString::number(s.color1, 16).toUpper()
		<< QStringLiteral("0x") + QString::number(s.color2, 16).toUpper();

	QString line = QStringLiteral("SetPlayerAttachedObject(playerid, %1);").arg(args.join(QStringLiteral(", ")));

	if (withNote && !s.note.isEmpty())
	{
		line += QStringLiteral(" //") + s.note;
	}
	return line;
}

bool parseAttachInput(const QString& text, AttachSlot& slot, int* slotIndex, QString* error)
{
	static const QRegularExpression call(QStringLiteral(
		R"(SetPlayerAttachedObject\s*\(([^;]*)\))"),
		QRegularExpression::CaseInsensitiveOption
	);
	const auto match = call.match(text);
	const bool fullCall = match.hasMatch();
	QStringList args = (fullCall ? match.captured(1) : text).split(',');

	if (fullCall)
	{
		args.removeFirst();
	}
	double v[16] = {};
	const int n = int(qMin<qsizetype>(args.size(), 16));

	for (int i = 0; i < n; ++i)
	{
		if (!parseNumber(args[i], v[i]))
		{
			return fail(error, Lang::getText("ERR_INVALID_VALUE").arg(args[i].trimmed()));
		}
	}
	const int k = fullCall ? 1 : 0;

	if (fullCall && slotIndex)
	{
		*slotIndex = int(v[0]);
	}
	if (n - k < 2)
	{
		return fail(error, Lang::getText("ERR_NEED_OBJECT_BONE"));
	}
	AttachSlot s;
	s.used = true;
	s.model = int(v[k]);
	s.bone = int(v[k + 1]);

	if (s.bone < 1 || s.bone > constants::MAX_BONE_COUNT)
	{
		return fail(error, Lang::getText("ERR_INVALID_BONE"));
	}
	const auto get = [&](int i, double def)
		{
			return float(k + i < n ? v[k + i] : def);
		};
	s.offset = QVector3D(get(2, 0), get(3, 0), get(4, 0));
	s.rotation = QVector3D(get(5, 0), get(6, 0), get(7, 0));
	s.scale = QVector3D(get(8, 1), get(9, 1), get(10, 1));

	if (k + 11 < n)
	{
		s.color1 = quint32(qint64(v[k + 11]));
	}
	if (k + 12 < n)
	{
		s.color2 = quint32(qint64(v[k + 12]));
	}
	slot = s;
	return true;
}

QString colorToHex(quint32 argb)
{
	return QString::number(argb & 0xFFFFFFu, 16).toUpper().rightJustified(6, '0');
}

bool hexToColor(const QString& hex, quint32& argb)
{
	QString t = hex.trimmed();

	if (t.startsWith('#'))
	{
		t = t.mid(1);
	}
	if (t.length() != 6)
	{
		return false;
	}
	bool ok = false;
	const quint32 rgb = t.toUInt(&ok, 16);

	if (!ok)
	{
		return false;
	}
	argb = 0xFF000000u | rgb;
	return true;
}
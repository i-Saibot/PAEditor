#include "storage/paestorage.h"
#include "storage/jsonfile.h"


namespace
{

QJsonArray readArray(const QString& dir, const QString& name)
{
	return jsonfile::read(dir + QLatin1Char('/') + name + QStringLiteral(".json"))[name].toArray();
}
void writeArray(const QString& dir, const QString& name, const QJsonArray& arr)
{
	jsonfile::write(dir + QLatin1Char('/') + name + QStringLiteral(".json"), QJsonObject{ { name, arr } });
}

}

QList<int> PaeStorage::objects() const
{
	QList<int> out;
	const QJsonArray arr = readArray(resourcesDir(), QStringLiteral("objects"));

	for (const QJsonValue& v : arr)
	{
		out << v.toObject()["modelid"].toInt();
	}
	return out;
}

void PaeStorage::setObjects(const QList<int>& models) const
{
	QJsonArray arr;

	for (int m : models)
	{
		arr.append(QJsonObject{ { "modelid", m } });
	}
	writeArray(resourcesDir(), QStringLiteral("objects"), arr);
}

bool PaeStorage::addObject(int model) const
{
	QList<int> list = objects();

	if (list.contains(model))
	{
		return false;
	}
	list.append(model);
	setObjects(list);
	return true;
}

QStringList PaeStorage::colors() const
{
	QStringList out;
	const QJsonArray arr = readArray(resourcesDir(), QStringLiteral("colors"));

	for (const QJsonValue& v : arr)
	{
		out << v.toObject()["hex"].toString();
	}
	return out;
}

void PaeStorage::setColors(const QStringList& hex) const
{
	QJsonArray arr;

	for (const QString& h : hex)
	{
		arr.append(QJsonObject{ { "hex", h } });
	}
	writeArray(resourcesDir(), QStringLiteral("colors"), arr);
}

bool PaeStorage::addColor(const QString& hex) const
{
	QStringList list = colors();

	if (list.contains(hex, Qt::CaseInsensitive))
	{
		return false;
	}
	list << hex;
	setColors(list);
	return true;
}

QList<FavoriteAnimation> PaeStorage::animations() const
{
	QList<FavoriteAnimation> out;
	const QJsonArray arr = readArray(resourcesDir(), QStringLiteral("animations"));

	for (const QJsonValue& v : arr)
	{
		const QJsonObject o = v.toObject();
		out.append({ o["name"].toString(), o["library_index"].toInt(constants::INVALID_ANIMATION_ID) });
	}
	return out;
}

void PaeStorage::setAnimations(const QList<FavoriteAnimation>& list) const
{
	QJsonArray arr;

	for (const FavoriteAnimation& a : list)
	{
		arr.append(QJsonObject{ { "name", a.name },{ "library_index", a.index } });
	}
	writeArray(resourcesDir(), QStringLiteral("animations"), arr);
}

bool PaeStorage::addAnimation(const FavoriteAnimation& animation) const
{
	QList<FavoriteAnimation> list = animations();

	for (const FavoriteAnimation& a : list)
	{
		if (a.index == animation.index)
		{
			return false;
		}
	}
	list.append(animation);
	setAnimations(list);
	return true;
}
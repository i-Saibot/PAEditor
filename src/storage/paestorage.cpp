#include "storage/paestorage.h"
#include "storage/jsonfile.h"
#include "languages.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QRegularExpression>


namespace
{

QString jsonFloat(float v)
{
	if (qAbs(v) < 0.0000005f)
	{
		v = 0.0f;
	}
	QString s = QString::number(double(v), 'f', 6);

	while (s.endsWith('0'))
	{
		s.chop(1);
	}
	if (s.endsWith('.'))
	{
		s.append('0');
	}
	if (s == QLatin1String("-0.0"))
	{
		s = QStringLiteral("0.0");
	}
	return s;
}

QString jsonString(const QString& s)
{
	return QString::fromUtf8(QJsonDocument(QJsonArray{ s }).toJson(QJsonDocument::Compact)).mid(1).chopped(1);
}

QByteArray projectToText(const AttachProject& p)
{
	QStringList items;

	for (int i = 0; i < constants::MAX_ATTACH_SLOTS; ++i)
	{
		const AttachSlot& s = p.items[size_t(i)];

		if (!s.used)
		{
			continue;
		}
		QStringList f;

		const auto add = [&f](const char* key, const QString& value)
			{
				f << QStringLiteral("\"%1\": %2").arg(QLatin1String(key), value);
			};
		add("slotid", QString::number(i));
		add("boneid", QString::number(s.bone));
		add("objectid", QString::number(s.model));
		add("fOffsetX", jsonFloat(s.offset.x()));
		add("fOffsetY", jsonFloat(s.offset.y()));
		add("fOffsetZ", jsonFloat(s.offset.z()));
		add("fRotX", jsonFloat(s.rotation.x()));
		add("fRotY", jsonFloat(s.rotation.y()));
		add("fRotZ", jsonFloat(s.rotation.z()));
		add("fScaleX", jsonFloat(s.scale.x()));
		add("fScaleY", jsonFloat(s.scale.y()));
		add("fScaleZ", jsonFloat(s.scale.z()));
		add("materialcolor1", QString::number(qint32(s.color1)));
		add("materialcolor2", QString::number(qint32(s.color2)));
		add("note", jsonString(s.note.isEmpty() ? QStringLiteral("-") : s.note));

		items << QStringLiteral("        {\n            ") + f.join(QStringLiteral(",\n            ")) + QStringLiteral("\n        }");
	}
	QString text = QStringLiteral("{\n    \"skinid\": %1,\n    \"animation\": %2,\n    \"attach\": ").arg(p.skin).arg(p.animation);
	text += items.isEmpty() ? QStringLiteral("[]") : QStringLiteral("[\n") + items.join(QStringLiteral(",\n")) + QStringLiteral("\n    ]");
	text += QStringLiteral("\n}");
	return text.toUtf8();
}

}

void PaeStorage::setRoot(const QString& root)
{
	m_root = QDir::cleanPath(root);
}

QString PaeStorage::root() const
{
	return m_root;
}

QString PaeStorage::importDir() const
{
	return m_root + QStringLiteral("/projects/import");
}

QString PaeStorage::exportDir() const
{
	return m_root + QStringLiteral("/projects/export");
}

QString PaeStorage::resourcesDir() const
{
	return m_root + QStringLiteral("/resources");
}

QString PaeStorage::projectFile(const QString& name) const
{
	return importDir() + QLatin1Char('/') + name + QStringLiteral(".json");
}

QString PaeStorage::exportFile(const QString& name) const
{
	return exportDir() + QLatin1Char('/') + name + QStringLiteral(".txt");
}

QString PaeStorage::listFile() const
{
	return importDir() + QStringLiteral("/.list.json");
}

bool PaeStorage::isValidProjectName(const QString& name, QString* error)
{
	static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9_]+$"));
	QString message;

	if (name.isEmpty())
	{
		message = Lang::getText("ENTER_PROJECT_NAME");
	}
	else if (name.length() > constants::MAX_PROJECT_NAME_LENGTH)
	{
		message = Lang::getText("PROJECT_NAME_TOO_LONG").arg(constants::MAX_PROJECT_NAME_LENGTH);
	}
	else if (!re.match(name).hasMatch())
	{
		message = Lang::getText("PROJECT_NAME_CHARS");
	}
	if (error && !message.isEmpty())
	{
		*error = message;
	}
	return message.isEmpty();
}

QStringList PaeStorage::projects() const
{
	QStringList out;
	const QJsonArray arr = jsonfile::read(listFile())["list"].toArray();

	for (const QJsonValue& v : arr)
	{
		const QString name = v.toObject()["name"].toString();

		if (!name.isEmpty() && !out.contains(name))
		{
			out << name;
		}
	}
	return out;
}

bool PaeStorage::projectExists(const QString& name) const
{
	return QFile::exists(projectFile(name));
}

bool PaeStorage::createProject(const QString& name, const AttachProject& project, QString* error)
{
	if (!isValidProjectName(name, error))
	{
		return false;
	}
	if (projectExists(name))
	{
		if (error)
		{
			*error = Lang::getText("PROJECT_EXISTS");
		}
		return false;
	}
	if (!saveProject(name, project))
	{
		if (error)
		{
			*error = Lang::getText("WRITE_FAILED").arg(projectFile(name));
		}
		return false;
	}
	QJsonObject list = jsonfile::read(listFile());
	QJsonArray arr = list["list"].toArray();

	arr.append(QJsonObject{ { "name", name } });
	list["list"] = arr;
	jsonfile::write(listFile(), list);
	return true;
}

bool PaeStorage::loadProject(const QString& name, AttachProject& project, QString* error) const
{
	bool ok = false;
	const QJsonObject o = jsonfile::read(projectFile(name), &ok);

	if (!ok)
	{
		if (error)
		{
			*error = Lang::getText("PROJECT_FILE_BROKEN").arg(projectFile(name));
		}
		return false;
	}
	project = AttachProject::fromPaeJson(o);
	return true;
}

bool PaeStorage::saveProject(const QString& name, const AttachProject& project) const
{
	QDir().mkpath(importDir());
	QFile f(projectFile(name));

	if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
	{
		return false;
	}
	const QByteArray data = projectToText(project);
	return f.write(data) == data.size();
}

void PaeStorage::removeFromList(const QString& name)
{
	QJsonObject list = jsonfile::read(listFile());
	QJsonArray arr = list["list"].toArray();

	for (int i = arr.size() - 1; i >= 0; --i)
	{
		if (arr[i].toObject()["name"].toString() == name)
		{
			arr.removeAt(i);
		}
	}
	list["list"] = arr;
	jsonfile::write(listFile(), list);
}
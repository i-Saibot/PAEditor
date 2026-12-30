#include "storage/paestorage.h"
#include "languages.h"
#include "constants.h"
#include "version.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>


namespace
{

struct Row
{
	QStringList fields;
	QString colors;
	QString comment;
};

QString exportNumber(float v, int decimals)
{
	QString t = QString::number(double(v), 'f', decimals);

	if (t.startsWith(QLatin1Char('-')) && t.mid(1).remove(QLatin1Char('0')).remove(QLatin1Char('.')).isEmpty())
	{
		t.remove(0, 1);
	}
	return t;
}

QList<Row> makeRows(const AttachProject& project)
{
	QList<Row> rows;

	for (const AttachSlot& s : project.items)
	{
		if (!s.hasModel())
		{
			continue;
		}
		Row row;

		row.fields
			<< QString::number(rows.size())
			<< QString::number(s.model)
			<< QString::number(s.bone)
			<< exportNumber(s.offset.x(), 4)
			<< exportNumber(s.offset.y(), 4)
			<< exportNumber(s.offset.z(), 4)
			<< exportNumber(s.rotation.x(), 2)
			<< exportNumber(s.rotation.y(), 2)
			<< exportNumber(s.rotation.z(), 2)
			<< exportNumber(s.scale.x(), 3)
			<< exportNumber(s.scale.y(), 3)
			<< exportNumber(s.scale.z(), 3);

		if (s.color1 || s.color2)
		{
			row.colors = QStringLiteral(", 0x%1, 0x%2").arg(
				QString::number(s.color1, 16).toUpper(),
				QString::number(s.color2, 16).toUpper()
			);
		}
		row.comment = s.note;
		rows.append(row);
	}
	return rows;
}

QString formatRows(const QList<Row>& rows)
{
	QString text;

	for (const Row& row : rows)
	{
		text += QStringLiteral("SetPlayerAttachedObject(playerid, %1%2);").arg(
			row.fields.join(QStringLiteral(", ")),
			row.colors
		);
		if (!row.comment.isEmpty())
		{
			text += QStringLiteral(" // ") + row.comment;
		}
		text += QLatin1Char('\n');
	}
	return text;
}

}

bool PaeStorage::exportProject(
	const QString& name,
	const AttachProject& project,
	const QString& skinName,
	QString* path,
	QString* error) const
{
	const QString file = exportFile(name);
	QDir().mkpath(exportDir());
	const bool exists = QFile::exists(file);
	QFile f(file);

	if (!f.open(QIODevice::Append))
	{
		if (error)
		{
			*error = Lang::getText("CANNOT_OPEN").arg(file);
		}
		return false;
	}
	QString text;

	if (!exists)
	{
		text = QStringLiteral("// %1 v%2 · %3 · github.com/i-Saibot/PAEditor\n").arg(
			QCoreApplication::applicationName(),
			QCoreApplication::applicationVersion(),
			QCoreApplication::organizationName()
		);
	}
	QString user = qEnvironmentVariable("USERNAME");

	if (user.isEmpty())
	{
		user = qEnvironmentVariable("USER", QStringLiteral("PAEditor"));
	}
	const QString skin = skinName.isEmpty()
		? QString::number(project.skin)
		: QStringLiteral("%1 (%2)").arg(project.skin).arg(skinName);

	text += QStringLiteral("\n// %1 | %2 %3 | %4\n").arg(
			QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss")),
			Lang::getText("EXPORT_SKIN"),
			skin,
			user
	);
	text += formatRows(makeRows(project));

	const QByteArray data = text.toUtf8();

	if (f.write(data) != data.size() || !f.flush())
	{
		if (error)
		{
			*error = f.errorString();
		}
		return false;
	}
	if (path)
	{
		*path = file;
	}
	return true;
}
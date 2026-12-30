#include "languages.h"
#include "constants.h"

#include <QMap>
#include <QCoreApplication>
#include <QFile>
#include <QString>
#include <QDir>
#include <QTextStream>


namespace Lang
{

QMap<QString, QString> g_languages;
QString g_currentFile;

}

QList<Lang::LanguageInfo> Lang::findLanguages()
{
	QList<LanguageInfo> result;
	const QDir dir(QCoreApplication::applicationDirPath() + constants::LANGUAGES_DIR);

	const QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Name);

	for (const QFileInfo& info : files)
	{
		QFile file(info.absoluteFilePath());

		if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
		{
			continue;
		}
		QTextStream in(&file);

		while (!in.atEnd())
		{
			const QString line = in.readLine().trimmed();
			const qsizetype eq = line.indexOf(u'=');

			if (eq < 0)
			{
				continue;
			}
			if (line.left(eq).trimmed() == QStringLiteral("LANGUAGE_NAME"))
			{
				result.append({ info.fileName(), line.mid(eq + 1).trimmed() });
				break;
			}
		}
	}
	return result;
}

bool Lang::load(const QString& file)
{
	QFile f(QCoreApplication::applicationDirPath() + constants::LANGUAGES_DIR + file);

	if (!f.open(QIODevice::ReadOnly))
	{
		return false;
	}
	Lang::g_languages.clear();

	const QStringList lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
	QString pending;

	for (QString line : std::as_const(lines))
	{
		line = line.trimmed();

		if (!pending.isEmpty())
		{
			line = pending + line;
			pending.clear();
		}
		if (line.endsWith(QLatin1Char('\\')) && !line.endsWith(QStringLiteral("\\\\")))
		{
			line.chop(1);
			pending = line + QLatin1Char('\n');
			continue;
		}
		if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
		{
			continue;
		}
		const qsizetype eq = line.indexOf(QLatin1Char('='));

		if (eq <= 0)
		{
			continue;
		}
		QString value = line.mid(eq + 1).trimmed();
		value.replace(QStringLiteral("\\n"), QStringLiteral("\n"));

		Lang::g_languages[line.left(eq).trimmed()] = value;
	}
	Lang::g_currentFile = file;
	return true;
}

QString Lang::getText(QString key)
{
	const auto it = Lang::g_languages.find(key);
	return (it != Lang::g_languages.end()) ? it.value() : key;
}

QString Lang::getBoneName(int boneId)
{
	QString key = QStringLiteral("BONE_%1").arg(boneId);

	const auto it = Lang::g_languages.find(key);
	return (it != Lang::g_languages.end()) ? it.value() : key;
}

QString Lang::currentFile()
{
	return g_currentFile;
}

QString Lang::currentName()
{
	return getText(QStringLiteral("LANGUAGE_NAME"));
}
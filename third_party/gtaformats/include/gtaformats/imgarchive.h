#pragma once

#include <QByteArray>
#include <QFile>
#include <QHash>
#include <QString>

class ImgArchive
{
public:
	bool open(const QString &path, QString *error = nullptr);

	QString path() const { return m_file.fileName(); }
	int count() const { return int(m_entries.size()); }
	bool contains(const QString &name) const;
	QByteArray read(const QString &name);
	QStringList names() const { return m_entries.keys(); }

private:
	struct Entry
	{
		quint64 offset = 0;
		quint64 size = 0;
	};

	QFile m_file;
	QHash<QString, Entry> m_entries;
};
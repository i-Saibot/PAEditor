#include "storage/jsonfile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>


namespace
{

QString decodeCp1251(const QByteArray& data)
{
	static const char16_t high[64] =
	{
		0x0402, 0x0403, 0x201A, 0x0453, 0x201E, 0x2026, 0x2020, 0x2021, 0x20AC, 0x2030,
		0x0409, 0x2039, 0x040A, 0x040C, 0x040B, 0x040F, 0x0452, 0x2018, 0x2019, 0x201C,
		0x201D, 0x2022, 0x2013, 0x2014, 0xFFFD, 0x2122, 0x0459, 0x203A, 0x045A, 0x045C,
		0x045B, 0x045F, 0x00A0, 0x040E, 0x045E, 0x0408, 0x00A4, 0x0490, 0x00A6, 0x00A7,
		0x0401, 0x00A9, 0x0404, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x0407, 0x00B0, 0x00B1,
		0x0406, 0x0456, 0x0491, 0x00B5, 0x00B6, 0x00B7, 0x0451, 0x2116, 0x0454, 0x00BB,
		0x0458, 0x0405, 0x0455, 0x0457
	};
	QString out;
	out.reserve(data.size());

	for (const char ch : data)
	{
		const auto c = static_cast<unsigned char>(ch);

		if (c < 0x80)
		{
			out.append(QChar(c));
		}
		else if (c < 0xC0)
		{
			out.append(QChar(high[c - 0x80]));
		}
		else
		{
			out.append(QChar(char16_t(0x0410 + (c - 0xC0))));
		}
	}
	return out;
}

}

QJsonObject jsonfile::read(const QString& path, bool* ok)
{
	QFile f(path);

	if (!f.open(QIODevice::ReadOnly))
	{
		if (ok)
		{
			*ok = false;
		}
		return {};
	}
	const QByteArray raw = f.readAll();

	QJsonParseError err;
	QJsonDocument doc = QJsonDocument::fromJson(raw, &err);

	if (err.error != QJsonParseError::NoError)
	{
		doc = QJsonDocument::fromJson(decodeCp1251(raw).toUtf8(), &err);
	}
	if (ok)
	{
		*ok = err.error == QJsonParseError::NoError && doc.isObject();
	}
	return doc.object();
}

bool jsonfile::write(const QString& path, const QJsonObject& object)
{
	QDir().mkpath(QFileInfo(path).absolutePath());
	QSaveFile f(path);

	if (!f.open(QIODevice::WriteOnly))
	{
		return false;
	}
	const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Indented);

	if (f.write(data) != data.size())
	{
		return false;
	}
	return f.commit();
}
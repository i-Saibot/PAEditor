#pragma once

#include <QByteArray>
#include <QHash>
#include <QImage>
#include <QString>

struct TxdTexture
{
	QString name;
	QString mask;
	QImage image;
	bool hasAlpha = false;
};

class TxdDictionary
{
public:
	bool load(const QByteArray &data, QString *error = nullptr);

	const TxdTexture *find(const QString &name) const;
	int count() const { return int(m_textures.size()); }
	void insert(const TxdTexture &texture) { m_textures.insert(texture.name.toLower(), texture); }

private:
	QHash<QString, TxdTexture> m_textures;
};
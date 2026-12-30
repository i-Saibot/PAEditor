#pragma once

#include "dffclump.h"
#include "ifpanim.h"
#include "imgarchive.h"
#include "txddict.h"

#include <QHash>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <vector>

struct ModelDef
{
	enum Kind { Object, Ped };

	int id = -1;
	QString model;
	QString txd;
	Kind kind = Object;
	quint32 flags = 0;

	bool twoSided() const { return flags & 0x200000; }
};

class GameData
{
public:
	static QString standardDir(const QString &root);
	static QString customDir(const QString &root);

	static void setTranslator(std::function<QString(const char *)> translator);

	using Progress = std::function<void(const QString &stage, int percent)>;
	bool load(const QString &root, QStringList *log, const Progress &progress = {});

	bool skinModel(int id, QString &model, QString &txd, QString *error = nullptr) const;
	QList<int> skinIds() const;
	int nextSkin(int current, int dir) const;
	const ModelDef *objectDef(int id) const;

	const ModelDef *def(int id) const;
	QList<int> pedIds() const { return m_pedIds; }

	std::shared_ptr<DffClump> clump(const QString &model, QString *error = nullptr, bool cache = true);
	std::shared_ptr<TxdDictionary> txd(const QString &name, QString *error = nullptr, bool cache = true);
	QString txdParent(const QString &txd) const { return m_txdParents.value(txd.toLower()); }

	const TxdTexture *fallbackTexture(const QString &texName);
	const TxdTexture *findTexture(const QString &txdName, const QString &texName);

	QByteArray file(const QString &name);
	bool hasFile(const QString &name) const;
	QString fileStamp(const QString &name) const;

	QList<int> customSkinIds() const;
	QList<int> standardSkinIds() const;
	QList<int> customObjectIds() const;
	QList<int> standardObjectIds() const;
	static constexpr float kMaxListedRadius = 10.0f;

	static QString playerModelName() { return QStringLiteral("__cj"); }
	bool hasPlayerModel() const { return m_playerImg != nullptr; }

	QStringList animLibraries() const;
	std::shared_ptr<IfpLibrary> animLibrary(const QString &name, QString *error = nullptr);

	int archiveCount() const { return int(m_archives.size()); }
	int defCount() const { return int(m_defs.size()); }

private:
	enum class IdeSource { Standard, CustomSkins, CustomObjects };
	void parseIde(const QString &path, IdeSource source);
	std::shared_ptr<DffClump> buildPlayerClump(QString *error);
	std::shared_ptr<TxdDictionary> buildPlayerTxd();
	QImage playerTexture(const QString &txd, const QString &texture);

	void loadArchiveIndex(const QString &root, const QString &stdImg, const Progress &progress);

	std::unique_ptr<ImgArchive> m_playerImg;
	QHash<QString, QString> m_textureIndex;
	QHash<QString, float> m_modelRadius;

	std::vector<std::unique_ptr<ImgArchive>> m_archives;
	QHash<QString, QString> m_looseFiles;
	QHash<int, ModelDef> m_defs;
	QSet<int> m_customIds;
	QHash<QString, QString> m_txdParents;
	QList<int> m_pedIds;

	QHash<QString, std::shared_ptr<DffClump>> m_clumps;
	QHash<QString, std::shared_ptr<TxdDictionary>> m_txds;

	struct AnimSource
	{
		QString path;
		int archive = -1;
		QString entry;
	};
	QMap<QString, AnimSource> m_animSources;
	QHash<QString, std::shared_ptr<IfpLibrary>> m_anims;
};
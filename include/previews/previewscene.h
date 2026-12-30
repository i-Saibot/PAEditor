#pragma once

#include "gamedata.h"

#include <QHash>
#include <QImage>
#include <QMatrix4x4>
#include <QSet>
#include <QStringList>
#include <QVector>
#include <QVector3D>
#include <QVector4D>

#include <memory>


struct PreviewSource
{
	QString model;
	QString txd;
	QString stamp;
	bool twoSided = false;
};

struct PreviewVertex
{
	float pos[3];
	float nrm[3];
	float uv[2];
};

struct PreviewBatch
{
	QString texture;
	QVector4D color{ 1, 1, 1, 1 };
	int first = 0;
	int count = 0;
};

struct PreviewGlow
{
	QVector3D position;
	DffLight light;
};

struct PreviewScene
{
	QVector<PreviewVertex> vertices;
	QVector<quint32> indices;
	QVector<PreviewBatch> opaque;
	QVector<PreviewBatch> translucent;
	QVector<PreviewGlow> glows;
	QHash<QString, QImage> images;
	QSet<QString> blendTextures;
	QMatrix4x4 mvp;
	float halfExtent = 1.0f;
	bool cullBackFaces = true;
};

class PreviewSceneBuilder
{
public:
	bool build(GameData& data, int kind, const PreviewSource& src, PreviewScene& scene);
	void clear();

private:
	using TxdRefs = QHash<QString, std::shared_ptr<TxdDictionary>>;

	void addAtomics(const DffClump& clump, const QVector<QMatrix4x4>& world, int kind, PreviewScene& scene);

	void addGeometry(
		const DffGeometry& geometry,
		const QVector<QVector3D>& pos,
		const QVector<QVector3D>& nrm,
		PreviewScene& scene
	);
	void loadTexture(const QString& name, PreviewScene& scene);
	const TxdTexture* findTexture(const QString& name);
	std::shared_ptr<TxdDictionary> cachedTxd(const QString& name);

	GameData* m_data = nullptr;
	const PreviewSource* m_source = nullptr;
	bool m_keepInGameData = false;

	TxdRefs m_usedTxds;
	TxdRefs m_txdCache;
	QStringList m_txdOrder;
};
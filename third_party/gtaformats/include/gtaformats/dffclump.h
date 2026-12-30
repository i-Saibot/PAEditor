#pragma once

#include <QByteArray>
#include <QColor>
#include <QMatrix4x4>
#include <QString>
#include <QVector>
#include <QVector2D>
#include <QVector3D>

#include <array>
#include <cstdint>

struct DffFrame
{
	QMatrix4x4 local;
	int parent = -1;
	QString name;
	int hanimId = -1;
};

struct DffMaterial
{
	QColor color = Qt::white;
	QString texture;
	QString mask;
};

struct DffTriangle
{
	uint16_t v[3];
	uint16_t material;
};

struct DffLight
{
	QVector3D position;
	QColor color;
	float coronaSize = 0.0f;
};

struct DffGeometry
{
	uint32_t flags = 0;
	QVector<QVector3D> positions;
	QVector<QVector3D> normals;
	QVector<QVector2D> uvs;
	QVector<DffTriangle> triangles;
	QVector<DffMaterial> materials;

	bool skinned = false;
	int numBones = 0;
	QVector<std::array<uint8_t, 4>> boneIndices;
	QVector<std::array<float, 4>> boneWeights;
	QVector<QMatrix4x4> inverseBind;

	QVector<DffLight> lights;

	bool modulateColor() const { return flags & 0x40; }
};

struct DffAtomic
{
	int frame = -1;
	int geometry = -1;
};

class DffClump
{
public:
	bool load(const QByteArray &data, QString *error = nullptr, int index = 0);

	QVector<DffFrame> frames;
	QVector<DffGeometry> geometries;
	QVector<DffAtomic> atomics;

	QVector<int> boneIds;
	QVector<int> boneFrames;

	int frameByHAnimId(int id) const;
	void rebuildBonesFromSkin();
	int frameByName(const QString &name) const;

	void computeWorld(const QVector<QMatrix4x4> &local, QVector<QMatrix4x4> &world) const;
	QVector<QMatrix4x4> bindLocals() const;

	static void skin(
		const DffGeometry &geo,
		const QVector<QMatrix4x4> &boneWorld,
		QVector<QVector3D> &outPos,
		QVector<QVector3D> &outNrm
	);
};

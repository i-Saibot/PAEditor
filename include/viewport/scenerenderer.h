#pragma once

#include "dffclump.h"

#include <QHash>
#include <QMatrix4x4>
#include <QOpenGLBuffer>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <QSet>
#include <QVector>

#include <map>
#include <memory>
#include <vector>


class GameData;

struct ScenePart
{
	int first = 0;
	int count = 0;
	QOpenGLTexture* texture = nullptr;
	QVector4D color{ 1, 1, 1, 1 };
	bool blend = false;
	int material = 0;
};

struct SceneMesh
{
	int geometry = -1;
	int frame = -1;
	bool skinned = false;
	bool gpuSkin = false;
	QVector<QMatrix4x4> skinMats;
	QOpenGLVertexArrayObject vao;
	QOpenGLBuffer vbo{ QOpenGLBuffer::VertexBuffer };
	QOpenGLBuffer ibo{ QOpenGLBuffer::IndexBuffer };
	QVector<ScenePart> parts;
};

struct SceneObject
{
	std::shared_ptr<DffClump> clump;
	QVector<QMatrix4x4> world;
	std::vector<std::unique_ptr<SceneMesh>> meshes;
	QVector3D bmin, bmax;
	QString error;
	bool twoSided = false;
	bool hasLights = false;
};

struct SceneItem
{
	int model = 0;
	QMatrix4x4 matrix;
	quint32 colors[2] = { 0, 0 };
};

struct SceneFrame
{
	QMatrix4x4 projection;
	QMatrix4x4 view;
	float groundZ = 0.0f;
	bool showGrid = true;
	bool showScene = true;
	QVector<QMatrix4x4> pedWorld;
	QVector<SceneItem> items;
};

struct MeshUniforms
{
	int proj = -1;
	int view = -1;
	int tex = -1;
	int unlit = -1;
	int model = -1;
	int skinned = -1;
	int bones = -1;
	int color = -1;
	int hasTex = -1;
};

struct FloorUniforms
{
	int proj = -1;
	int view = -1;
	int z = -1;
};

class SceneRenderer : protected QOpenGLExtraFunctions
{
public:
	void setGameData(GameData* data);
	void initialize();
	void release();
	void setPed(const DffClump* clump, const QString& txd);
	float updateSkinning(const DffClump& clump, const QVector<QMatrix4x4>& world, bool needFloor);
	void draw(const SceneFrame& frame);
	const SceneObject* find(int model) const;

private:
	using Meshes = std::vector<std::unique_ptr<SceneMesh>>;

	void buildGrid();
	void drawFloor(const SceneFrame& frame);
	void destroyMeshes(Meshes& meshes);
	void buildMeshes(const DffClump& clump, const QString& txd, Meshes& out, bool skipDamage);
	void uploadMesh(SceneMesh& mesh, const DffGeometry& g, const QVector<uint16_t>& indices);
	const SceneObject* object(int model);
	void computeBounds(SceneObject& obj);
	void setCulling(bool enabled, const QMatrix4x4& matrix);

	void drawMeshes(
		const Meshes& meshes,
		const QMatrix4x4& base,
		const QVector<QMatrix4x4>& world,
		bool blendPass,
		const quint32* colors = nullptr
	);
	QOpenGLTexture* texture(const QString& txd, const QString& name);

	GameData* m_data = nullptr;
	Meshes m_pedMeshes;
	std::map<int, std::unique_ptr<SceneObject>> m_objects;
	QHash<QString, QOpenGLTexture*> m_textures;
	QSet<QOpenGLTexture*> m_blendTextures;
	QVector<QMatrix4x4> m_skinBones;

	QOpenGLShaderProgram m_program;
	QOpenGLShaderProgram m_floorProgram;
	MeshUniforms m_u;
	FloorUniforms m_floorU;
	QOpenGLVertexArrayObject m_gridVao;
	QOpenGLBuffer m_gridVbo{ QOpenGLBuffer::VertexBuffer };
	int m_gridVertices = 0;
};
#include "viewport/scenerenderer.h"
#include "gamedata.h"
#include "languages.h"

#include <QOpenGLPixelTransferOptions>

#include <cfloat>
#include <cstddef>


namespace
{

struct Vertex
{
	float pos[3];
	float nrm[3];
	float uv[2];
	float boneIdx[4];
	float boneWgt[4];
};

constexpr int MAX_GPU_BONES = 48;
constexpr float FLOOR_HALF = 6.0f;

void expand(QVector3D& min, QVector3D& max, const QVector3D& p, float r = 0.0f)
{
	min = QVector3D(qMin(min.x(), p.x() - r), qMin(min.y(), p.y() - r), qMin(min.z(), p.z() - r));
	max = QVector3D(qMax(max.x(), p.x() + r), qMax(max.y(), p.y() + r), qMax(max.z(), p.z() + r));
}

template <typename Position>
float lowestUsed(const DffGeometry& g, const Position& position)
{
	float z = FLT_MAX;

	for (const DffTriangle& t : g.triangles)
	{
		for (int k = 0; k < 3; ++k)
		{
			if (t.v[k] < g.positions.size())
			{
				z = qMin(z, position(int(t.v[k])));
			}
		}
	}
	return z;
}

}

void SceneRenderer::setGameData(GameData* data)
{
	m_data = data;
}

void SceneRenderer::initialize()
{
	initializeOpenGLFunctions();

	m_program.addShaderFromSourceFile(QOpenGLShader::Vertex, QStringLiteral(":/shaders/scene.vert"));
	m_program.addShaderFromSourceFile(QOpenGLShader::Fragment, QStringLiteral(":/shaders/scene.frag"));
	m_program.link();

	m_floorProgram.addShaderFromSourceFile(QOpenGLShader::Vertex, QStringLiteral(":/shaders/floor.vert"));
	m_floorProgram.addShaderFromSourceFile(QOpenGLShader::Fragment, QStringLiteral(":/shaders/floor.frag"));
	m_floorProgram.link();

	m_u.proj = m_program.uniformLocation("uProj");
	m_u.view = m_program.uniformLocation("uView");
	m_u.tex = m_program.uniformLocation("uTex");
	m_u.unlit = m_program.uniformLocation("uUnlit");
	m_u.model = m_program.uniformLocation("uModel");
	m_u.skinned = m_program.uniformLocation("uSkinned");
	m_u.bones = m_program.uniformLocation("uBones");
	m_u.color = m_program.uniformLocation("uColor");
	m_u.hasTex = m_program.uniformLocation("uHasTex");
	m_floorU.proj = m_floorProgram.uniformLocation("uProj");
	m_floorU.view = m_floorProgram.uniformLocation("uView");
	m_floorU.z = m_floorProgram.uniformLocation("uZ");

	m_gridVao.create();
	m_gridVbo.create();
	buildGrid();
}

void SceneRenderer::release()
{
	destroyMeshes(m_pedMeshes);

	for (auto& [id, obj] : m_objects)
	{
		destroyMeshes(obj->meshes);
	}
	m_objects.clear();
	qDeleteAll(m_textures);
	m_textures.clear();
	m_blendTextures.clear();
	m_gridVbo.destroy();
	m_gridVao.destroy();
	m_floorProgram.removeAllShaders();
}

void SceneRenderer::setPed(const DffClump* clump, const QString& txd)
{
	destroyMeshes(m_pedMeshes);

	if (clump)
	{
		buildMeshes(*clump, txd, m_pedMeshes, false);
	}
}

float SceneRenderer::updateSkinning(const DffClump& clump, const QVector<QMatrix4x4>& world, bool needFloor)
{
	float minZ = FLT_MAX;

	for (auto& m : m_pedMeshes)
	{
		const DffGeometry& g = clump.geometries[m->geometry];

		if (!m->skinned)
		{
			if (needFloor)
			{
				minZ = qMin(minZ, lowestUsed(g, [&](int i)
					{
						return world[m->frame].map(g.positions[i]).z();
					}));
			}
			continue;
		}
		m_skinBones.resize(g.numBones);

		for (int b = 0; b < g.numBones; ++b)
		{
			const int f = b < clump.boneFrames.size() ? clump.boneFrames[b] : -1;
			m_skinBones[b] = f >= 0 ? world[f] : QMatrix4x4();
		}
		if (m->gpuSkin)
		{
			m->skinMats.resize(g.numBones);

			for (int b = 0; b < g.numBones; ++b)
			{
				m->skinMats[b] = m_skinBones[b] * g.inverseBind[b];
			}
			if (!needFloor)
			{
				continue;
			}
		}
		QVector<QVector3D> pos, nrm;
		DffClump::skin(g, m_skinBones, pos, nrm);

		if (needFloor)
		{
			minZ = qMin(minZ, lowestUsed(g, [&pos](int i)
				{
					return i < pos.size() ? pos[i].z() : FLT_MAX;
				}));
		}
		if (m->gpuSkin)
		{
			continue;
		}
		QVector<Vertex> verts(pos.size());

		for (int i = 0; i < pos.size(); ++i)
		{
			verts[i] = { { pos[i].x(), pos[i].y(), pos[i].z() },{ nrm[i].x(), nrm[i].y(), nrm[i].z() },
				{ g.uvs[i].x(), g.uvs[i].y() },{ 0, 0, 0, 0 },{ 0, 0, 0, 0 } };
		}
		m->vbo.bind();
		m->vbo.write(0, verts.constData(), int(verts.size() * sizeof(Vertex)));
		m->vbo.release();
	}
	return minZ;
}

void SceneRenderer::draw(const SceneFrame& frame)
{
	glClearColor(0.118f, 0.118f, 0.122f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);

	if (frame.showGrid)
	{
		drawFloor(frame);
	}
	QVector<const SceneObject*> objects;

	for (const SceneItem& item : frame.items)
	{
		objects << object(item.model);
	}
	m_program.bind();
	m_program.setUniformValue(m_u.proj, frame.projection);
	m_program.setUniformValue(m_u.view, frame.view);
	m_program.setUniformValue(m_u.tex, 0);
	m_program.setUniformValue(m_u.unlit, 0);

	for (int pass = 0; pass < 2 && frame.showScene; ++pass)
	{
		const bool blend = pass == 1;

		if (blend)
		{
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		}
		setCulling(true, QMatrix4x4());
		drawMeshes(m_pedMeshes, QMatrix4x4(), frame.pedWorld, blend);

		for (int i = 0; i < objects.size(); ++i)
		{
			const SceneObject* obj = objects[i];

			if (!obj->clump)
			{
				continue;
			}
			const SceneItem& item = frame.items[i];
			setCulling(!obj->twoSided, item.matrix);
			drawMeshes(obj->meshes, item.matrix, obj->world, blend, item.colors);
		}
	}
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glFrontFace(GL_CCW);

	m_program.release();
	glDisable(GL_DEPTH_TEST);
}

const SceneObject* SceneRenderer::find(int model) const
{
	const auto it = m_objects.find(model);
	return it == m_objects.end() ? nullptr : it->second.get();
}

void SceneRenderer::buildGrid()
{
	const float h = FLOOR_HALF;
	const float quad[] = { -h, -h, 0, h, -h, 0, h, h, 0, -h, -h, 0, h, h, 0, -h, h, 0 };

	m_gridVertices = 6;

	m_gridVao.bind();
	m_gridVbo.bind();
	m_gridVbo.allocate(quad, int(sizeof(quad)));

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);

	m_gridVao.release();
	m_gridVbo.release();
}

void SceneRenderer::drawFloor(const SceneFrame& frame)
{
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);

	m_floorProgram.bind();
	m_floorProgram.setUniformValue(m_floorU.proj, frame.projection);
	m_floorProgram.setUniformValue(m_floorU.view, frame.view);
	m_floorProgram.setUniformValue(m_floorU.z, frame.groundZ);

	m_gridVao.bind();

	glDrawArrays(GL_TRIANGLES, 0, m_gridVertices);

	m_gridVao.release();
	m_floorProgram.release();

	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

void SceneRenderer::destroyMeshes(Meshes& meshes)
{
	for (auto& m : meshes)
	{
		m->vbo.destroy();
		m->ibo.destroy();
		m->vao.destroy();
	}
	meshes.clear();
}

QOpenGLTexture* SceneRenderer::texture(const QString& txd, const QString& name)
{
	if (name.isEmpty() || !m_data)
	{
		return nullptr;
	}
	const QString key = txd + QLatin1Char('/') + name;

	if (const auto it = m_textures.constFind(key); it != m_textures.constEnd())
	{
		return *it;
	}
	QOpenGLTexture* tex = nullptr;

	if (const TxdTexture* t = m_data->findTexture(txd, name))
	{
		const QImage img = t->image.convertToFormat(QImage::Format_RGBA8888);
		tex = new QOpenGLTexture(QOpenGLTexture::Target2D);
		tex->setSize(img.width(), img.height());
		tex->setFormat(QOpenGLTexture::RGBA8_UNorm);
		tex->setMipLevels(tex->maximumMipLevels());
		tex->allocateStorage(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8);

		QOpenGLPixelTransferOptions opts;
		opts.setAlignment(4);
		tex->setData(0, QOpenGLTexture::RGBA, QOpenGLTexture::UInt8, img.constBits(), &opts);
		tex->generateMipMaps();
		tex->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear, QOpenGLTexture::Linear);
		tex->setWrapMode(QOpenGLTexture::Repeat);

		bool translucent = false;

		for (int y = 0; t->hasAlpha && y < img.height() && !translucent; ++y)
		{
			const uchar* line = img.constScanLine(y);

			for (int x = 0; x < img.width(); ++x)
			{
				if (line[x * 4 + 3] < 250)
				{
					translucent = true;
					break;
				}
			}
		}
		if (translucent)
		{
			m_blendTextures.insert(tex);
		}
	}
	m_textures.insert(key, tex);
	return tex;
}

void SceneRenderer::buildMeshes(const DffClump& clump, const QString& txd, Meshes& out, bool skipDamage)
{
	for (const DffAtomic& a : clump.atomics)
	{
		const DffGeometry& g = clump.geometries[a.geometry];

		if (g.positions.isEmpty() || g.triangles.isEmpty())
		{
			continue;
		}
		if (skipDamage)
		{
			const QString& fn = clump.frames[a.frame].name;

			if (fn.endsWith(QLatin1String("_dam"), Qt::CaseInsensitive)
				|| fn.endsWith(QLatin1String("_vlo"), Qt::CaseInsensitive))
			{
				continue;
			}
		}
		auto mesh = std::make_unique<SceneMesh>();
		mesh->geometry = a.geometry;
		mesh->frame = a.frame;
		mesh->skinned = g.skinned;
		mesh->gpuSkin = g.skinned && g.numBones <= MAX_GPU_BONES;

		const int vertexCount = int(g.positions.size());
		QVector<uint16_t> indices;

		indices.reserve(g.triangles.size() * 3);

		const int numMats = qMax(1, int(g.materials.size()));

		for (int m = 0; m < numMats; ++m)
		{
			ScenePart part;
			part.first = indices.size();
			part.material = m;

			for (const DffTriangle& t : g.triangles)
			{
				if (int(t.material) != m && !(m == 0 && t.material >= numMats))
				{
					continue;
				}
				if (t.v[0] >= vertexCount || t.v[1] >= vertexCount || t.v[2] >= vertexCount)
				{
					continue;
				}
				indices << t.v[0] << t.v[1] << t.v[2];
			}
			part.count = indices.size() - part.first;

			if (part.count == 0)
			{
				continue;
			}
			if (m < g.materials.size())
			{
				const DffMaterial& mat = g.materials[m];

				if (mat.texture.compare(QLatin1String("invisible"), Qt::CaseInsensitive) == 0)
				{
					continue;
				}
				part.texture = texture(txd, mat.texture);

				if (g.modulateColor())
				{
					part.color = QVector4D(mat.color.redF(), mat.color.greenF(), mat.color.blueF(), mat.color.alphaF());
				}
				part.blend = part.color.w() < 0.999f || m_blendTextures.contains(part.texture);
			}
			mesh->parts << part;
		}
		uploadMesh(*mesh, g, indices);
		out.push_back(std::move(mesh));
	}
}

void SceneRenderer::uploadMesh(SceneMesh& mesh, const DffGeometry& g, const QVector<uint16_t>& indices)
{
	QVector<Vertex> verts(g.positions.size());

	for (int i = 0; i < g.positions.size(); ++i)
	{
		const QVector3D& p = g.positions[i];
		const QVector3D& n = g.normals[i];
		const QVector2D& t = g.uvs[i];
		Vertex& v = verts[i];

		v =
		{ 
			{ p.x(), p.y(), p.z() },
			{ n.x(), n.y(), n.z() },
			{ t.x(), t.y() },
			{ 0, 0, 0, 0 },
			{ 0, 0, 0, 0 }
		};
		if (mesh.gpuSkin && i < g.boneIndices.size() && i < g.boneWeights.size())
		{
			for (int k = 0; k < 4; ++k)
			{
				const int bone = g.boneIndices[i][size_t(k)];
				const float w = g.boneWeights[i][size_t(k)];

				if (bone < g.numBones && w > 0.0f)
				{
					v.boneIdx[k] = float(bone);
					v.boneWgt[k] = w;
				}
			}
		}
	}
	mesh.vao.create();
	mesh.vao.bind();
	mesh.vbo.create();
	mesh.vbo.setUsagePattern(g.skinned && !mesh.gpuSkin ? QOpenGLBuffer::DynamicDraw : QOpenGLBuffer::StaticDraw);
	mesh.vbo.bind();
	mesh.vbo.allocate(verts.constData(), int(verts.size() * sizeof(Vertex)));
	mesh.ibo.create();
	mesh.ibo.bind();
	mesh.ibo.allocate(indices.constData(), int(indices.size() * sizeof(uint16_t)));

	const auto attribute = [this](int index, int size, size_t offset)
		{
			glEnableVertexAttribArray(index);
			glVertexAttribPointer(index, size, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offset));
		};
	attribute(0, 3, offsetof(Vertex, pos));
	attribute(1, 3, offsetof(Vertex, nrm));
	attribute(2, 2, offsetof(Vertex, uv));
	attribute(3, 4, offsetof(Vertex, boneIdx));
	attribute(4, 4, offsetof(Vertex, boneWgt));

	mesh.vao.release();
	mesh.vbo.release();
	mesh.ibo.release();
}

const SceneObject* SceneRenderer::object(int model)
{
	if (const auto it = m_objects.find(model); it != m_objects.end())
	{
		return it->second.get();
	}
	auto obj = std::make_unique<SceneObject>();
	const ModelDef* d = m_data ? m_data->objectDef(model) : nullptr;

	if (!d)
	{
		obj->error = Lang::getText("MODEL_NOT_IN_IDE").arg(model);
	}
	else
	{
		obj->twoSided = d->twoSided();
		obj->clump = m_data->clump(d->model, &obj->error);

		if (obj->clump)
		{
			obj->clump->computeWorld(obj->clump->bindLocals(), obj->world);
			buildMeshes(*obj->clump, d->txd, obj->meshes, true);
			computeBounds(*obj);
		}
	}
	const SceneObject* raw = obj.get();
	m_objects.emplace(model, std::move(obj));
	return raw;
}

void SceneRenderer::computeBounds(SceneObject& obj)
{
	obj.bmin = QVector3D(FLT_MAX, FLT_MAX, FLT_MAX);
	obj.bmax = -obj.bmin;

	for (const auto& m : obj.meshes)
	{
		for (const QVector3D& p : obj.clump->geometries[m->geometry].positions)
		{
			expand(obj.bmin, obj.bmax, obj.world[m->frame].map(p));
		}
	}
	if (obj.meshes.empty())
	{
		obj.bmin = obj.bmax = QVector3D();
	}
	for (const DffAtomic& a : std::as_const(obj.clump->atomics))
	{
		if (a.geometry < 0 || a.geometry >= obj.clump->geometries.size() || a.frame < 0 || a.frame >= obj.world.size())
		{
			continue;
		}
		for (const DffLight& l : obj.clump->geometries[a.geometry].lights)
		{
			expand(obj.bmin, obj.bmax, obj.world[a.frame].map(l.position), l.coronaSize * 0.5f);
			obj.hasLights = true;
		}
	}
}

void SceneRenderer::setCulling(bool enabled, const QMatrix4x4& matrix)
{
	if (!enabled)
	{
		glDisable(GL_CULL_FACE);
		return;
	}
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glFrontFace(matrix.determinant() < 0.0 ? GL_CW : GL_CCW);
}

void SceneRenderer::drawMeshes(
	const Meshes& meshes,
	const QMatrix4x4& base,
	const QVector<QMatrix4x4>& world,
	bool blendPass,
	const quint32* colors)
{
	for (const auto& m : meshes)
	{
		m_program.setUniformValue(m_u.model, m->skinned ? base : base * world[m->frame]);

		const bool gpuSkin = m->gpuSkin && !m->skinMats.isEmpty();

		m_program.setUniformValue(m_u.skinned, int(gpuSkin));

		if (gpuSkin)
		{
			m_program.setUniformValueArray(m_u.bones, m->skinMats.constData(), m->skinMats.size());
		}
		m->vao.bind();

		for (const ScenePart& p : m->parts)
		{
			QVector4D color = p.color;
			bool blend = p.blend;

			if (colors && p.material < 2 && colors[p.material] != 0)
			{
				const quint32 c = colors[p.material];
				color = QVector4D(((c >> 16) & 0xFF) / 255.0f, ((c >> 8) & 0xFF) / 255.0f, (c & 0xFF) / 255.0f, ((c >> 24) & 0xFF) / 255.0f);
				blend = blend || color.w() < 0.999f;
			}
			if (blend != blendPass)
			{
				continue;
			}
			m_program.setUniformValue(m_u.color, color);
			m_program.setUniformValue(m_u.hasTex, int(p.texture != nullptr));

			if (p.texture)
			{
				p.texture->bind(0);
			}
			glDrawElements(GL_TRIANGLES, p.count, GL_UNSIGNED_SHORT,
				reinterpret_cast<void*>(qintptr(p.first) * sizeof(uint16_t)));

			if (p.texture)
			{
				p.texture->release(0);
			}
		}
		m->vao.release();
	}
}
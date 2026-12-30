#include "previews/previewscene.h"
#include "previews/previews.h"

#include <QtMath>

#include <cfloat>
#include <cmath>


namespace
{
	
constexpr int TXD_CACHE_SIZE = 8;

void applyStance(const DffClump& clump, const IfpAnimation& anim, QVector<QMatrix4x4>& local)
{
	for (const IfpBone& b : anim.bones)
	{
		int f = clump.frameByHAnimId(b.boneId);

		if (f < 0)
		{
			f = clump.frameByName(b.name);
		}
		if (f < 0 || b.keys.isEmpty())
		{
			continue;
		}
		if (b.boneId == 301 || b.boneId == 302)
		{
			const int parent = clump.frames[f].parent;

			if (parent >= 0 && clump.frames[parent].hanimId != 3)
			{
				continue;
			}
		}
		const IfpKey k = b.sample(0.0f);

		QMatrix4x4 m;
		m.translate(b.hasTrans ? k.trans : local[f].column(3).toVector3D());
		m.rotate(k.rot);
		local[f] = m;
	}
}

void expand(QVector3D& min, QVector3D& max, const QVector3D& p, float r = 0.0f)
{
	min = QVector3D(qMin(min.x(), p.x() - r), qMin(min.y(), p.y() - r), qMin(min.z(), p.z() - r));
	max = QVector3D(qMax(max.x(), p.x() + r), qMax(max.y(), p.y() + r), qMax(max.z(), p.z() + r));
}

QVector3D vertexPos(const PreviewVertex& v)
{
	return { v.pos[0], v.pos[1], v.pos[2] };
}

QHash<QString, float> textureWeights(const QHash<QString, QImage>& images)
{
	QHash<QString, float> weights;

	for (auto it = images.cbegin(); it != images.cend(); ++it)
	{
		if (it->isNull())
		{
			continue;
		}
		const QImage small = it->scaled(
			32,
			32,
			Qt::IgnoreAspectRatio,
			Qt::FastTransformation).convertToFormat(QImage::Format_RGBA8888
		);
		double chroma = 0.0, luma = 0.0, luma2 = 0.0;
		const int count = small.width() * small.height();

		for (int y = 0; y < small.height(); ++y)
		{
			const uchar* line = small.constScanLine(y);

			for (int x = 0; x < small.width(); ++x)
			{
				const int r = line[x * 4], g = line[x * 4 + 1], b = line[x * 4 + 2];

				chroma += (qMax(r, qMax(g, b)) - qMin(r, qMin(g, b))) / 255.0;

				const double l = (0.299 * r + 0.587 * g + 0.114 * b) / 255.0;

				luma += l;
				luma2 += l * l;
			}
		}
		const double mean = luma / count;
		const double spread = std::sqrt(qMax(0.0, luma2 / count - mean * mean));

		weights.insert(it.key(), float(0.15 + chroma / count + spread));
	}
	return weights;
}

float visibleArea(
	const PreviewScene& scene,
	const QHash<QString, float>& weights,
	const QVector3D& dir,
	bool texturedOnly)
{
	float sum = 0.0f;

	for (const QVector<PreviewBatch>* list : { &scene.opaque, &scene.translucent })
	{
		for (const PreviewBatch& b : *list)
		{
			if (texturedOnly && scene.images.value(b.texture).isNull())
			{
				continue;
			}
			const float weight = texturedOnly ? weights.value(b.texture, 0.15f) : 1.0f;

			for (int t = b.first; t + 2 < b.first + b.count; t += 3)
			{
				const QVector3D a = vertexPos(scene.vertices[scene.indices[t]]);

				const QVector3D n = QVector3D::crossProduct(
					vertexPos(scene.vertices[scene.indices[t + 1]]) - a,
					vertexPos(scene.vertices[scene.indices[t + 2]]) - a
				);
				sum += weight * qMax(0.0f, QVector3D::dotProduct(n, dir));
			}
		}
	}
	return sum;
}

QVector3D viewDirection(int kind, const PreviewScene& scene)
{
	const bool skin = kind == PreviewRenderer::Skin;
	const float yaw = qDegreesToRadians(skin ? 72.0f : 40.0f);
	const float pitch = qDegreesToRadians(skin ? 6.0f : 24.0f);
	const QVector3D dir(qCos(pitch) * qCos(yaw), qCos(pitch) * qSin(yaw), qSin(pitch));

	if (skin)
	{
		return dir;
	}
	const auto weights = textureWeights(scene.images);
	const QVector3D flipped(-dir.x(), -dir.y(), dir.z());
	float front = visibleArea(scene, weights, dir, true);
	float back = visibleArea(scene, weights, flipped, true);

	if (front + back <= 0.0f)
	{
		front = visibleArea(scene, weights, dir, false);
		back = visibleArea(scene, weights, flipped, false);
	}
	if (back > front * 1.1f || (back * 1.1f >= front && flipped.y() < dir.y()))
	{
		return flipped;
	}
	return dir;
}

void setupCamera(int kind, PreviewScene& scene)
{
	QVector3D bmin(FLT_MAX, FLT_MAX, FLT_MAX), bmax(-FLT_MAX, -FLT_MAX, -FLT_MAX);

	for (const PreviewVertex& v : std::as_const(scene.vertices))
	{
		expand(bmin, bmax, vertexPos(v));
	}
	for (const PreviewGlow& glow : std::as_const(scene.glows))
	{
		expand(bmin, bmax, glow.position, glow.light.coronaSize);
	}
	const QVector3D center = (bmin + bmax) * 0.5f;
	QMatrix4x4 view;

	view.lookAt(center + viewDirection(kind, scene) * 50.0f, center, QVector3D(0, 0, 1));

	QVector3D vmin(FLT_MAX, FLT_MAX, FLT_MAX), vmax(-FLT_MAX, -FLT_MAX, -FLT_MAX);

	for (const PreviewVertex& v : std::as_const(scene.vertices))
	{
		expand(vmin, vmax, view.map(vertexPos(v)));
	}
	for (const PreviewGlow& glow : std::as_const(scene.glows))
	{
		expand(vmin, vmax, view.map(glow.position), glow.light.coronaSize);
	}
	const float half = qMax(0.01f, qMax(vmax.x() - vmin.x(), vmax.y() - vmin.y()) * 0.5f * 1.08f);
	const float cx = (vmin.x() + vmax.x()) * 0.5f;
	const float cy = (vmin.y() + vmax.y()) * 0.5f;
	QMatrix4x4 proj;

	proj.ortho(cx - half, cx + half, cy - half, cy + half, -vmax.z() - 1.0f, -vmin.z() + 1.0f);

	scene.mvp = proj * view;
	scene.halfExtent = half;
}

}

bool PreviewSceneBuilder::build(GameData& data, int kind, const PreviewSource& src, PreviewScene& scene)
{
	m_data = &data;
	m_source = &src;
	m_keepInGameData = src.model == GameData::playerModelName();

	auto clump = data.clump(src.model, nullptr, m_keepInGameData);

	if (!clump)
	{
		return false;
	}
	QVector<QMatrix4x4> local = clump->bindLocals();
	QVector<QMatrix4x4> world;

	if (kind == PreviewRenderer::Skin)
	{
		if (auto lib = data.animLibrary(QStringLiteral("PED")))
		{
			const int index = lib->indexOf(QStringLiteral("IDLE_stance"));

			if (index >= 0)
			{
				applyStance(*clump, lib->animations[index], local);
			}
		}
	}
	clump->computeWorld(local, world);
	addAtomics(*clump, world, kind, scene);
	m_usedTxds.clear();

	if ((scene.vertices.isEmpty() || scene.indices.isEmpty()) && scene.glows.isEmpty())
	{
		return false;
	}
	scene.cullBackFaces = !(kind == PreviewRenderer::Object && src.twoSided);
	setupCamera(kind, scene);
	return true;
}

void PreviewSceneBuilder::clear()
{
	m_usedTxds.clear();
	m_txdCache.clear();
	m_txdOrder.clear();
}

void PreviewSceneBuilder::addAtomics(
	const DffClump& clump,
	const QVector<QMatrix4x4>& world,
	int kind,
	PreviewScene& scene)
{
	for (const DffAtomic& a : clump.atomics)
	{
		if (a.geometry < 0 || a.geometry >= clump.geometries.size() || a.frame < 0 || a.frame >= world.size())
		{
			continue;
		}
		const DffGeometry& g = clump.geometries[a.geometry];

		for (const DffLight& l : g.lights)
		{
			scene.glows.append({ world[a.frame].map(l.position), l });
		}
		if (g.positions.isEmpty() || g.triangles.isEmpty())
		{
			continue;
		}
		if (kind == PreviewRenderer::Object)
		{
			const QString& fn = clump.frames[a.frame].name;

			if (fn.endsWith(QLatin1String("_dam"), Qt::CaseInsensitive)
				|| fn.endsWith(QLatin1String("_vlo"), Qt::CaseInsensitive))
			{
				continue;
			}
		}
		QVector<QVector3D> pos, nrm;
		const int n = g.positions.size();

		if (g.skinned && g.numBones > 0 && g.boneIndices.size() >= n && g.boneWeights.size() >= n
			&& g.normals.size() >= n && g.inverseBind.size() >= g.numBones)
		{
			QVector<QMatrix4x4> bones(g.numBones);

			for (int b = 0; b < g.numBones && b < clump.boneFrames.size(); ++b)
			{
				if (clump.boneFrames[b] >= 0 && clump.boneFrames[b] < world.size())
				{
					bones[b] = world[clump.boneFrames[b]];
				}
			}
			DffClump::skin(g, bones, pos, nrm);
		}
		else
		{
			const QMatrix4x4& m = world[a.frame];
			pos.resize(n);
			nrm.resize(n);

			for (int i = 0; i < n; ++i)
			{
				pos[i] = m.map(g.positions[i]);
				nrm[i] = i < g.normals.size() ? m.mapVector(g.normals[i]).normalized() : QVector3D(0, 0, 1);
			}
		}
		addGeometry(g, pos, nrm, scene);
	}
}

void PreviewSceneBuilder::addGeometry(
	const DffGeometry& g,
	const QVector<QVector3D>& pos,
	const QVector<QVector3D>& nrm,
	PreviewScene& scene)
{
	const int n = g.positions.size();
	const quint32 base = quint32(scene.vertices.size());

	for (int i = 0; i < n; ++i)
	{
		const QVector2D uv = i < g.uvs.size() ? g.uvs[i] : QVector2D();

		scene.vertices.append(
			PreviewVertex{
			{ pos[i].x(), pos[i].y(), pos[i].z() },
			{ nrm[i].x(), nrm[i].y(), nrm[i].z() },
			{ uv.x(), uv.y() } }
		);
	}
	const int numMats = qMax(1, int(g.materials.size()));

	for (int m = 0; m < numMats; ++m)
	{
		PreviewBatch batch;
		batch.first = scene.indices.size();

		for (const DffTriangle& t : g.triangles)
		{
			if (int(t.material) != m && !(m == 0 && t.material >= numMats))
			{
				continue;
			}
			if (t.v[0] >= n || t.v[1] >= n || t.v[2] >= n)
			{
				continue;
			}
			scene.indices << base + t.v[0] << base + t.v[1] << base + t.v[2];
		}
		batch.count = scene.indices.size() - batch.first;

		if (batch.count == 0)
		{
			continue;
		}
		bool blend = false;

		if (m < g.materials.size())
		{
			const DffMaterial& mat = g.materials[m];
			batch.texture = mat.texture.toLower();

			if (batch.texture == QLatin1String("invisible"))
			{
				continue;
			}
			loadTexture(batch.texture, scene);

			if (g.modulateColor())
			{
				batch.color = QVector4D(mat.color.redF(), mat.color.greenF(), mat.color.blueF(), mat.color.alphaF());
			}
			blend = batch.color.w() < 0.999f || scene.blendTextures.contains(batch.texture);
		}
		(blend ? scene.translucent : scene.opaque) << batch;
	}
}

void PreviewSceneBuilder::loadTexture(const QString& name, PreviewScene& scene)
{
	if (name.isEmpty() || scene.images.contains(name))
	{
		return;
	}
	const TxdTexture* t = findTexture(name);
	const QImage img = t ? t->image.convertToFormat(QImage::Format_RGBA8888) : QImage();

	if (t && t->hasAlpha)
	{
		for (int y = 0; y < img.height() && !scene.blendTextures.contains(name); ++y)
		{
			const uchar* line = img.constScanLine(y);

			for (int x = 0; x < img.width(); ++x)
			{
				if (line[x * 4 + 3] < 250)
				{
					scene.blendTextures.insert(name);
					break;
				}
			}
		}
	}
	scene.images.insert(name, img);
}

const TxdTexture* PreviewSceneBuilder::findTexture(const QString& name)
{
	QString current = m_source->txd.toLower();

	for (int depth = 0; depth < 8 && !current.isEmpty(); ++depth)
	{
		auto it = m_usedTxds.find(current);

		if (it == m_usedTxds.end())
		{
			it = m_usedTxds.insert(current, cachedTxd(current));
		}
		if (*it)
		{
			if (const TxdTexture* t = (*it)->find(name))
			{
				return t;
			}
		}
		current = m_data->txdParent(current);
	}
	return m_data->fallbackTexture(name);
}

std::shared_ptr<TxdDictionary> PreviewSceneBuilder::cachedTxd(const QString& name)
{
	if (const auto it = m_txdCache.constFind(name); it != m_txdCache.constEnd())
	{
		m_txdOrder.removeOne(name);
		m_txdOrder.append(name);
		return *it;
	}
	auto txd = m_data->txd(name, nullptr, m_keepInGameData);
	m_txdCache.insert(name, txd);
	m_txdOrder.append(name);

	while (m_txdOrder.size() > TXD_CACHE_SIZE)
	{
		m_txdCache.remove(m_txdOrder.takeFirst());
	}
	return txd;
}
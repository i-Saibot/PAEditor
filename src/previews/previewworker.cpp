#include "previews/previewworker.h"
#include "previews/previews.h"
#include "gamedata.h"

#include <QDir>
#include <QImageReader>
#include <QImageWriter>
#include <QMutexLocker>


namespace
{
	
constexpr int MAX_QUEUE = 256;
const char* CACHE_KEY_NAME = "PAEKey";

QString cacheKey(const PreviewSource& src)
{
	return QStringLiteral("%1|%2|%3|%4").arg(src.model, src.txd, src.stamp, QCoreApplication::applicationVersion());
}

}

PreviewWorker::PreviewWorker(const QString& root, const QString& cacheDir, QOffscreenSurface* surface)
	: m_root(root), m_cacheDir(cacheDir), m_gl(surface)
{
}

PreviewWorker::~PreviewWorker() = default;

QList<PreviewWorker::Item> PreviewWorker::push(const Item& item)
{
	QMutexLocker lock(&m_mutex);
	QList<Item>& queue = m_renderQueue.removeOne(item) ? m_renderQueue : m_queue;
	queue.removeOne(item);
	queue.prepend(item);

	QList<Item> dropped;

	while (queue.size() > MAX_QUEUE)
	{
		dropped << queue.takeLast();
	}
	schedule();
	return dropped;
}

void PreviewWorker::cancel()
{
	QMutexLocker lock(&m_mutex);
	m_queue.clear();
	m_renderQueue.clear();
}

void PreviewWorker::schedule()
{
	if (!m_scheduled)
	{
		m_scheduled = true;
		QMetaObject::invokeMethod(this, &PreviewWorker::run, Qt::QueuedConnection);
	}
}

void PreviewWorker::reload()
{
	m_builder.clear();
	m_data = std::make_unique<GameData>();
	m_data->load(m_root, nullptr);
}

void PreviewWorker::shutdown()
{
	m_gl.release();
	m_builder.clear();
	m_data.reset();
}

bool PreviewWorker::takeNext(Item& item, bool& needsRender)
{
	QMutexLocker lock(&m_mutex);

	if (!m_queue.isEmpty())
	{
		item = m_queue.takeFirst();
		needsRender = false;
		return true;
	}
	if (!m_renderQueue.isEmpty())
	{
		item = m_renderQueue.takeFirst();
		needsRender = true;
		return true;
	}
	m_scheduled = false;
	return false;
}

void PreviewWorker::deferRender(const Item& item)
{
	QMutexLocker lock(&m_mutex);
	m_renderQueue.removeOne(item);
	m_renderQueue.append(item);
}

void PreviewWorker::run()
{
	if (!m_data)
	{
		reload();
	}
	Item item;
	bool needsRender = false;

	while (takeNext(item, needsRender))
	{
		const auto [kind, id] = item;
		PreviewSource src;

		if (!source(kind, id, src))
		{
			emit done(kind, id, QImage());
			continue;
		}
		const QString file = cacheFile(kind, id);

		if (!needsRender)
		{
			const QImage img = loadCached(file, src);

			if (img.isNull())
			{
				deferRender(item);
			}
			else
			{
				emit done(kind, id, img);
			}
			continue;
		}
		const QImage img = render(kind, src);

		if (!img.isNull())
		{
			saveCached(file, src, img);
		}
		emit done(kind, id, img);
	}
}

bool PreviewWorker::source(int kind, int id, PreviewSource& out) const
{
	if (kind == PreviewRenderer::Skin)
	{
		if (!m_data->skinModel(id, out.model, out.txd))
		{
			return false;
		}
	}
	else
	{
		const ModelDef* d = m_data->objectDef(id);

		if (!d)
		{
			return false;
		}
		out.model = d->model;
		out.txd = d->txd;
		out.twoSided = d->twoSided();
	}
	if (out.model == GameData::playerModelName())
	{
		out.stamp = QStringLiteral("player");
	}
	else
	{
		out.stamp = m_data->fileStamp(
			out.model + QStringLiteral(".dff")) + QLatin1Char('/') +
			m_data->fileStamp(out.txd + QStringLiteral(".txd"));
	}
	return true;
}

QString PreviewWorker::cacheFile(int kind, int id) const
{
	return QDir(m_cacheDir).filePath(
		QStringLiteral("%1_%2.png").arg(QChar(kind == PreviewRenderer::Skin ? u's' : u'o')).arg(id));
}

QImage PreviewWorker::loadCached(const QString& file, const PreviewSource& src) const
{
	QImageReader reader(file);

	if (!reader.canRead() || reader.text(QLatin1String(CACHE_KEY_NAME)) != cacheKey(src))
	{
		return {};
	}
	return reader.read();
}

void PreviewWorker::saveCached(const QString& file, const PreviewSource& src, const QImage& image) const
{
	QDir().mkpath(m_cacheDir);
	QImageWriter writer(file, "png");

	writer.setText(QLatin1String(CACHE_KEY_NAME), cacheKey(src));
	writer.write(image);
}

QImage PreviewWorker::render(int kind, const PreviewSource& src)
{
	PreviewScene scene;

	if (!m_builder.build(*m_data, kind, src, scene))
	{
		return {};
	}
	return m_gl.render(scene);
}
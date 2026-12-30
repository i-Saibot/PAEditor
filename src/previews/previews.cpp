#include "previews/previews.h"
#include "previews/previewworker.h"
#include "gamedata.h"

#include <QOffscreenSurface>
#include <QThread>


namespace
{
	
constexpr int MEMORY_CACHE_KB = 48 * 1024;

}

PreviewRenderer::PreviewRenderer(GameData* data, const QString& root, const QString& cacheDir, QObject* parent)
	: QObject(parent), m_data(data), m_memory(MEMORY_CACHE_KB)
{
	QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
	fmt.setSamples(0);

	m_surface = new QOffscreenSurface;
	m_surface->setFormat(fmt);
	m_surface->create();

	m_thread = new QThread(this);
	m_worker = new PreviewWorker(root, cacheDir, m_surface);
	m_worker->moveToThread(m_thread);

	connect(m_worker, &PreviewWorker::done, this, &PreviewRenderer::onDone, Qt::QueuedConnection);

	m_thread->start(QThread::LowPriority);
}

PreviewRenderer::~PreviewRenderer()
{
	m_worker->cancel();

	QMetaObject::invokeMethod(m_worker, &PreviewWorker::shutdown, Qt::BlockingQueuedConnection);
	m_thread->quit();
	m_thread->wait();

	delete m_worker;
	delete m_surface;
}

QImage PreviewRenderer::cached(Kind kind, int id) const
{
	const QImage* img = m_memory.object(key(kind, id));
	return img ? *img : QImage();
}

void PreviewRenderer::request(Kind kind, int id)
{
	const qint64 k = key(kind, id);

	if (m_memory.contains(k) || m_failed.contains(k))
	{
		return;
	}
	m_pending.insert(k);

	for (const auto& [droppedKind, droppedId] : m_worker->push({ kind, id }))
	{
		m_pending.remove(key(Kind(droppedKind), droppedId));
	}
}

bool PreviewRenderer::failed(Kind kind, int id) const
{
	return m_failed.contains(key(kind, id));
}

void PreviewRenderer::cancelPending()
{
	m_worker->cancel();
	m_pending.clear();
}

void PreviewRenderer::clear()
{
	cancelPending();
	m_memory.clear();
	m_failed.clear();
	QMetaObject::invokeMethod(m_worker, &PreviewWorker::reload, Qt::QueuedConnection);
	emit cleared();
}

QString PreviewRenderer::modelName(Kind kind, int id) const
{
	if (kind == Skin)
	{
		QString model, txd;

		if (!m_data->skinModel(id, model, txd))
		{
			return {};
		}
		return model == GameData::playerModelName() ? QStringLiteral("player") : model;
	}
	const ModelDef* d = m_data->objectDef(id);
	return d ? d->model : QString();
}

GameData* PreviewRenderer::data() const
{
	return m_data;
}

qint64 PreviewRenderer::key(Kind kind, int id)
{
	return (qint64(kind) << 32) | quint32(id);
}

void PreviewRenderer::onDone(int kind, int id, const QImage& image)
{
	const qint64 k = key(Kind(kind), id);
	m_pending.remove(k);

	if (image.isNull())
	{
		m_failed.insert(k);
	}
	else
	{
		m_memory.insert(k, new QImage(image), qMax<qsizetype>(1, image.sizeInBytes() / 1024));
	}
	emit ready(kind, id);
}
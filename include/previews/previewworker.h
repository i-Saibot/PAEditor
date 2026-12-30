#pragma once

#include "previewglrenderer.h"
#include "previewscene.h"

#include <QImage>
#include <QList>
#include <QMutex>
#include <QObject>
#include <QPair>

#include <memory>


class GameData;

class PreviewWorker : public QObject
{
	Q_OBJECT

public:
	using Item = QPair<int, int>;

	PreviewWorker(const QString& root, const QString& cacheDir, QOffscreenSurface* surface);
	~PreviewWorker() override;

	QList<Item> push(const Item& item);
	void cancel();

public slots:
	void reload();
	void shutdown();

signals:
	void done(int kind, int id, const QImage& image);

private:
	void run();
	void schedule();
	bool takeNext(Item& item, bool& needsRender);
	void deferRender(const Item& item);

	bool source(int kind, int id, PreviewSource& out) const;
	QString cacheFile(int kind, int id) const;
	QImage loadCached(const QString& file, const PreviewSource& src) const;
	void saveCached(const QString& file, const PreviewSource& src, const QImage& image) const;
	QImage render(int kind, const PreviewSource& src);

	QString m_root;
	QString m_cacheDir;
	std::unique_ptr<GameData> m_data;
	PreviewSceneBuilder m_builder;
	PreviewGlRenderer m_gl;

	QMutex m_mutex;
	QList<Item> m_queue;
	QList<Item> m_renderQueue;
	bool m_scheduled = false;
};
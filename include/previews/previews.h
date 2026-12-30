#pragma once

#include <QCache>
#include <QHash>
#include <QImage>
#include <QList>
#include <QObject>
#include <QSet>


class GameData;
class PreviewWorker;
class QOffscreenSurface;
class QThread;

class PreviewRenderer : public QObject
{
	Q_OBJECT

public:
	enum Kind
	{
		Skin,
		Object
	};
	PreviewRenderer(GameData* data, const QString& root, const QString& cacheDir, QObject* parent = nullptr);
	~PreviewRenderer() override;

	QImage cached(Kind kind, int id) const;
	void request(Kind kind, int id);
	bool failed(Kind kind, int id) const;
	QString modelName(Kind kind, int id) const;

	GameData* data() const;

	void cancelPending();
	void clear();

signals:
	void ready(int kind, int id);
	void cleared();

private:
	static qint64 key(Kind kind, int id);
	void onDone(int kind, int id, const QImage& image);

	GameData* m_data = nullptr;
	QThread* m_thread = nullptr;
	PreviewWorker* m_worker = nullptr;
	QOffscreenSurface* m_surface = nullptr;
	QCache<qint64, QImage> m_memory;
	QSet<qint64> m_failed;
	QSet<qint64> m_pending;
};
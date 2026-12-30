#pragma once

#include "previews/previews.h"
#include "ui/modelgrid/modelgridconstants.h"

#include <QCache>
#include <QPixmap>
#include <QStyledItemDelegate>


namespace ui
{

class TileDelegate : public QStyledItemDelegate
{
public:
	TileDelegate(PreviewRenderer* previews, PreviewRenderer::Kind kind, QObject* parent);

	bool scrolling = false;

	QSize tileSize
	{
		modelgrid::MIN_TILE_WIDTH,
		modelgrid::MIN_TILE_WIDTH + modelgrid::TEXT_HEIGHT
	};
	void clearPixmaps();
	QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override;
	void paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
	QPixmap pixmap(int id, int side, qreal dpr) const;

	PreviewRenderer* m_previews = nullptr;
	PreviewRenderer::Kind m_kind;
	mutable QCache<int, QPixmap> m_pixmaps;
};

}
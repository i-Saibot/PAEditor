#include "ui/modelgrid/modelgriddelegate.h"

#include <QImage>
#include <QPainter>


ui::TileDelegate::TileDelegate(PreviewRenderer* previews, PreviewRenderer::Kind kind, QObject* parent)
	: QStyledItemDelegate(parent), m_previews(previews), m_kind(kind), m_pixmaps(modelgrid::PIXMAP_CACHE_SIZE)
{
}

void ui::TileDelegate::clearPixmaps()
{
	m_pixmaps.clear();
}

QSize ui::TileDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const
{
	return tileSize;
}

void ui::TileDelegate::paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
	const int id = index.data(Qt::UserRole).toInt();
	const QString name = index.data(modelgrid::NAME_ROLE).toString();
	const bool selected = option.state & QStyle::State_Selected;
	const bool hover = option.state & QStyle::State_MouseOver;

	p->save();
	p->setRenderHint(QPainter::Antialiasing);

	const QRectF tile = QRectF(option.rect).adjusted(3, 3, -3, -3);

	p->setPen(QPen(selected ? QColor(0x6A, 0x6A, 0x6A) : QColor(0x36, 0x36, 0x36), 1));
	p->setBrush(selected ? QColor(0x3D, 0x3D, 0x3D) : hover ? QColor(0x31, 0x31, 0x31) : QColor(0x2A, 0x2A, 0x2A));
	p->drawRoundedRect(tile.adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);

	const int side = int(qMax(8.0, qMin(tile.width() - 12, tile.height() - 12 - modelgrid::TEXT_HEIGHT)));
	const QRect imageRect(int(tile.center().x()) - side / 2, int(tile.top()) + 6, side, side);
	const QPixmap pix = pixmap(id, side, p->device()->devicePixelRatioF());

	if (!pix.isNull())
	{
		p->drawPixmap(imageRect.topLeft(), pix);
	}
	else
	{
		const bool failed = m_previews->failed(m_kind, id);

		if (!failed && !scrolling)
		{
			m_previews->request(m_kind, id);
		}
		p->setPen(QColor(0x5E, 0x5E, 0x5E));

		QFont f = option.font;
		f.setPointSizeF(f.pointSizeF() * (failed ? 1.6 : 1.2));
		p->setFont(f);
		p->drawText(imageRect, Qt::AlignCenter, failed ? QStringLiteral("✕") : QStringLiteral("…"));
	}
	QFont idFont = option.font;

	idFont.setBold(true);
	p->setFont(idFont);
	p->setPen(QColor(0xE6, 0xE6, 0xE6));

	const QFontMetrics idMetrics(idFont);
	const QRectF idRect(tile.left() + 4, imageRect.bottom() + 4, tile.width() - 8, idMetrics.height());

	p->drawText(idRect, Qt::AlignHCenter | Qt::AlignTop, QString::number(id));

	QFont nameFont = option.font;

	nameFont.setPointSizeF(nameFont.pointSizeF() * 0.9);
	p->setFont(nameFont);
	p->setPen(QColor(0x8C, 0x8C, 0x8C));

	const QFontMetrics nameMetrics(nameFont);
	const QRectF nameRect(tile.left() + 4, idRect.bottom(), tile.width() - 8, nameMetrics.height());

	p->drawText(
		nameRect,
		Qt::AlignHCenter | Qt::AlignTop,
		nameMetrics.elidedText(name, Qt::ElideMiddle, int(nameRect.width()))
	);
	p->restore();
}

QPixmap ui::TileDelegate::pixmap(int id, int side, qreal dpr) const
{
	const int px = qRound(side * dpr);

	if (const QPixmap* cached = m_pixmaps.object(id); cached && cached->width() == px)
	{
		return *cached;
	}
	const QImage img = m_previews->cached(m_kind, id);

	if (img.isNull())
	{
		return {};
	}
	QPixmap pix = QPixmap::fromImage(img.scaled(px, px, Qt::KeepAspectRatio, Qt::SmoothTransformation));
	pix.setDevicePixelRatio(dpr);
	m_pixmaps.insert(id, new QPixmap(pix));
	return pix;
}
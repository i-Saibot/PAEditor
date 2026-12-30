#include "ui/icons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace
{

QPixmap render(ui::Icons::Kind kind, const QColor& color, int size, qreal dpr)
{
	QPixmap pm(qRound(size * dpr), qRound(size * dpr));
	pm.setDevicePixelRatio(dpr);
	pm.fill(Qt::transparent);

	QPainter p(&pm);
	p.setRenderHint(QPainter::Antialiasing);
	p.scale(size / 16.0, size / 16.0);

	QPen pen(color, kind >= ui::Icons::Kind::Bones ? 1.4 : 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
	p.setPen(pen);
	p.setBrush(Qt::NoBrush);

	switch (kind)
	{
		case ui::Icons::Kind::ChevronDown:
		{
			p.drawPolyline(QPolygonF{ QPointF(4.5, 6.5), QPointF(8, 10), QPointF(11.5, 6.5) });
			break;
		}
		case ui::Icons::Kind::ChevronRight:
		{
			p.drawPolyline(QPolygonF{ QPointF(6.5, 4.5), QPointF(10, 8), QPointF(6.5, 11.5) });
			break;
		}
		case ui::Icons::Kind::ChevronLeft:
		{
			p.drawPolyline(QPolygonF{ QPointF(9.5, 4.5), QPointF(6, 8), QPointF(9.5, 11.5) });
			break;
		}
		case ui::Icons::Kind::NavLeft:
		case ui::Icons::Kind::NavRight:
		{
			QPen bold(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
			p.setPen(bold);

			if (kind == ui::Icons::Kind::NavLeft)
			{
				p.drawPolyline(QPolygonF{ QPointF(10, 3.5), QPointF(5.5, 8), QPointF(10, 12.5) });
			}
			else
			{
				p.drawPolyline(QPolygonF{ QPointF(6, 3.5), QPointF(10.5, 8), QPointF(6, 12.5) });
			}
			break;
		}
		case ui::Icons::Kind::Bones:
		{
			p.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap));
			p.drawLine(QPointF(5, 11), QPointF(11, 5));
			p.setPen(Qt::NoPen);
			p.setBrush(color);

			for (const QPointF& c : { QPointF(3.4, 10.6), QPointF(5.4, 12.6), QPointF(10.6, 3.4), QPointF(12.6, 5.4) })
			{
				p.drawEllipse(c, 1.9, 1.9);
			}
			break;
		}
		case ui::Icons::Kind::Floor:
		{
			QPolygonF plane{ QPointF(4, 6), QPointF(14.5, 6), QPointF(12, 13), QPointF(1.5, 13) };
			p.drawPolygon(plane);
			p.setPen(QPen(color, 1.1));
			p.drawLine(QPointF(2.8, 9.5), QPointF(13.2, 9.5));
			p.drawLine(QPointF(7.5, 6), QPointF(6, 13));
			p.drawLine(QPointF(11, 6), QPointF(9.5, 13));
			break;
		}
		case ui::Icons::Kind::ViewCube:
		{
			const QPointF top(8, 2.5), left(2.8, 5.3), right(13.2, 5.3), center(8, 8.1);
			const QPointF bl(2.8, 11), br(13.2, 11), bottom(8, 13.8);
			p.drawPolygon(QPolygonF{ top, right, center, left });
			p.drawLine(left, bl);
			p.drawLine(right, br);
			p.drawLine(center, bottom);
			p.drawLine(bl, bottom);
			p.drawLine(br, bottom);
			break;
		}
		case ui::Icons::Kind::Camera:
		{
			p.drawRoundedRect(QRectF(2, 5, 12, 8.5), 1.8, 1.8);
			p.drawPolyline(QPolygonF{ QPointF(5.5, 5), QPointF(6.5, 3), QPointF(9.5, 3), QPointF(10.5, 5) });
			p.drawEllipse(QPointF(8, 9.2), 2.4, 2.4);
			break;
		}
		case ui::Icons::Kind::Folder:
		{
			QPainterPath path;
			path.moveTo(2, 4.5);
			path.lineTo(6.2, 4.5);
			path.lineTo(7.6, 6);
			path.lineTo(14, 6);
			path.lineTo(14, 12.8);
			path.lineTo(2, 12.8);
			path.closeSubpath();
			p.drawPath(path);
			break;
		}
		case ui::Icons::Kind::Export:
		{
			p.drawPolyline(QPolygonF{ QPointF(2.5, 9.5), QPointF(2.5, 13.2), QPointF(13.5, 13.2), QPointF(13.5, 9.5) });
			p.drawLine(QPointF(8, 2.8), QPointF(8, 10));
			p.drawPolyline(QPolygonF{ QPointF(5, 5.8), QPointF(8, 2.8), QPointF(11, 5.8) });
			break;
		}
		case ui::Icons::Kind::Globe:
		{
			p.drawEllipse(QPointF(8, 8), 6, 6);
			p.drawEllipse(QPointF(8, 8), 2.6, 6);
			p.drawLine(QPointF(2, 8), QPointF(14, 8));
			p.setPen(QPen(color, 1.1));
			p.drawLine(QPointF(3.2, 5), QPointF(12.8, 5));
			p.drawLine(QPointF(3.2, 11), QPointF(12.8, 11));
			break;
		}
		case ui::Icons::Kind::List:
		{
			p.resetTransform();
			p.setRenderHint(QPainter::Antialiasing, false);
			p.setPen(Qt::NoPen);
			p.setBrush(color);
			const int px = qRound(size * dpr);
			const int t = qMax(1, qRound(px / 9.0));
			const int x0 = qRound(px * 0.17);
			const int x1 = px - x0;
			const int gap = qRound(px * 0.27);
			const int mid = (px - t) / 2;

			for (int y : {mid - gap, mid, mid + gap})
			{
				p.drawRect(x0, y, x1 - x0, t);
			}
			break;
		}
		case ui::Icons::Kind::Edit:
		{
			QPainterPath pen;
			pen.moveTo(3, 13);
			pen.lineTo(3.6, 10.2);
			pen.lineTo(10.8, 3);
			pen.lineTo(13, 5.2);
			pen.lineTo(5.8, 12.4);
			pen.closeSubpath();
			p.drawPath(pen);
			p.drawLine(QPointF(9.4, 4.4), QPointF(11.6, 6.6));
			break;
		}
		case ui::Icons::Kind::Move:
		{
			p.drawLine(QPointF(8, 2), QPointF(8, 14));
			p.drawLine(QPointF(2, 8), QPointF(14, 8));
			p.drawPolyline(QPolygonF{ QPointF(6.2, 3.8), QPointF(8, 2), QPointF(9.8, 3.8) });
			p.drawPolyline(QPolygonF{ QPointF(6.2, 12.2), QPointF(8, 14), QPointF(9.8, 12.2) });
			p.drawPolyline(QPolygonF{ QPointF(3.8, 6.2), QPointF(2, 8), QPointF(3.8, 9.8) });
			p.drawPolyline(QPolygonF{ QPointF(12.2, 6.2), QPointF(14, 8), QPointF(12.2, 9.8) });
			break;
		}
		case ui::Icons::Kind::Rotate:
		{
			QPainterPath arc;
			arc.arcMoveTo(QRectF(2.5, 2.5, 11, 11), 60);
			arc.arcTo(QRectF(2.5, 2.5, 11, 11), 60, 290);
			p.drawPath(arc);
			p.drawPolyline(QPolygonF{ QPointF(10.2, 1.8), QPointF(10.8, 3.4), QPointF(9.2, 4.6) });
			break;
		}
		case ui::Icons::Kind::Scale:
		{
			p.drawRect(QRectF(2.5, 7.5, 6, 6));
			p.drawLine(QPointF(7, 9), QPointF(13.5, 2.5));
			p.drawPolyline(QPolygonF{ QPointF(9.5, 2.5), QPointF(13.5, 2.5), QPointF(13.5, 6.5) });
			break;
		}
		case ui::Icons::Kind::Check:
		{
			p.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
			p.drawPolyline(QPolygonF{ QPointF(3.5, 8.5), QPointF(6.5, 11.5), QPointF(12.5, 4.5) });
			break;
		}
		case ui::Icons::Kind::Cross:
		{
			p.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap));
			p.drawLine(QPointF(4.5, 4.5), QPointF(11.5, 11.5));
			p.drawLine(QPointF(11.5, 4.5), QPointF(4.5, 11.5));
			break;
		}
		case ui::Icons::Kind::Plus:
		{
			p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap));
			p.drawLine(QPointF(8, 3.5), QPointF(8, 12.5));
			p.drawLine(QPointF(3.5, 8), QPointF(12.5, 8));
			break;
		}
		case ui::Icons::Kind::Undo:
		case ui::Icons::Kind::Redo:
		{
			if (kind == ui::Icons::Kind::Redo)
			{
				p.translate(16, 0);
				p.scale(-1, 1);
			}
			QPainterPath arc;
			arc.moveTo(4, 7);
			arc.lineTo(10, 7);
			arc.cubicTo(13.5, 7, 13.5, 13, 10, 13);
			arc.lineTo(6.5, 13);
			p.drawPath(arc);
			p.drawPolyline(QPolygonF{ QPointF(6.5, 4.5), QPointF(4, 7), QPointF(6.5, 9.5) });
			break;
		}
		case ui::Icons::Kind::Play:
		{
			QPainterPath tri;
			tri.moveTo(5.5, 4);
			tri.lineTo(12, 8);
			tri.lineTo(5.5, 12);
			tri.closeSubpath();
			p.setBrush(color);
			p.drawPath(tri);
			break;
		}
		case ui::Icons::Kind::Pause:
		{
			p.setPen(Qt::NoPen);
			p.setBrush(color);
			p.drawRoundedRect(QRectF(4.5, 4, 2.6, 8), 0.8, 0.8);
			p.drawRoundedRect(QRectF(8.9, 4, 2.6, 8), 0.8, 0.8);
			break;
		}
	}
	return pm;
}

}

QIcon ui::Icons::make(Kind kind, const QColor& color, int size)
{
	QIcon icon;

	for (qreal dpr : {1.0, 1.25, 1.5, 1.75, 2.0, 2.5, 3.0})
	{
		icon.addPixmap(render(kind, color, size, dpr), QIcon::Normal);
		icon.addPixmap(render(kind, QColor(0x5A, 0x5A, 0x5A), size, dpr), QIcon::Disabled);
	}
	return icon;
}

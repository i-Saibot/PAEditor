#include "ui/viewport/viewportpainter.h"

#include "languages.h"

#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QStaticText>

#include <cmath>


namespace
{
	
const QColor AXIS_COLORS[constants::AXIS_COUNT] =
{
	QColor(236, 84, 84),
	QColor(110, 205, 90),
	QColor(82, 140, 245)
};
const QColor ACCENT(0x38, 0xA5, 0x84);
const QColor SHADOW(0, 0, 0, 110);
const QColor TEXT(235, 235, 235);

QColor axisColor(const Gizmo& gizmo, int axis)
{
	QColor c = AXIS_COLORS[axis];

	if (axis == gizmo.activeAxis())
	{
		return c.lighter(140);
	}
	if (gizmo.dragAxis() >= 0)
	{
		c.setAlpha(90);
	}
	return c;
}

void drawRings(
	QPainter& p,
	const Gizmo& gizmo,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size,
	const QPointF& center)
{
	const float r = frame.length * Gizmo::RING_RADIUS;

	for (int i = 0; i < constants::AXIS_COUNT; ++i)
	{
		QVector3D u, v;
		Gizmo::ringBasis(frame.dirs[i], u, v);
		QPolygonF poly;

		for (int k = 0; k <= Gizmo::RING_SEGMENTS; ++k)
		{
			const float t = float(k) / Gizmo::RING_SEGMENTS * 2.0f * float(M_PI);
			QPointF sp;

			if (camera.project(frame.origin + (u * std::cos(t) + v * std::sin(t)) * r, size, sp))
			{
				poly << sp;
			}
		}
		const bool active = i == gizmo.activeAxis();
		p.setBrush(Qt::NoBrush);
		p.setPen(QPen(SHADOW, active ? 6.0 : 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p.drawPolyline(poly);
		p.setPen(QPen(axisColor(gizmo, i), active ? 3.5 : 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p.drawPolyline(poly);
	}
	p.setPen(Qt::NoPen);
	p.setBrush(TEXT);
	p.drawEllipse(center, 3.0, 3.0);
}

void drawArrows(
	QPainter& p,
	const Gizmo& gizmo,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size, 
	const QPointF& center)
{
	for (int i = 0; i < constants::AXIS_COUNT; ++i)
	{
		QPointF se;

		if (!camera.project(frame.origin + frame.dirs[i] * frame.length, size, se))
		{
			continue;
		}
		const QPointF axis = se - center;
		const qreal l = std::hypot(axis.x(), axis.y());

		if (l < 1.0)
		{
			continue;
		}
		const QPointF dir = axis / l, perp(-dir.y(), dir.x());
		const QColor c = axisColor(gizmo, i);
		const qreal w = i == gizmo.activeAxis() ? 3.5 : 2.5;

		p.setPen(QPen(SHADOW, w + 2.5, Qt::SolidLine, Qt::RoundCap));
		p.drawLine(center + dir * 6, se);
		p.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap));
		p.drawLine(center + dir * 6, se);
		p.setPen(QPen(SHADOW, 1.5));
		p.setBrush(c);

		if (gizmo.mode() == GizmoMode::Translate)
		{
			QPainterPath cone;
			cone.moveTo(se + dir * 14);
			cone.lineTo(se + perp * 6.5 - dir * 2);
			cone.lineTo(se - perp * 6.5 - dir * 2);
			cone.closeSubpath();
			p.drawPath(cone);
		}
		else
		{
			p.drawRoundedRect(QRectF(se - QPointF(6, 6), QSizeF(12, 12)), 2, 2);
		}
		QFont f = p.font();
		f.setBold(true);
		p.setFont(f);
		p.setPen(c);
		p.drawText(se + dir * 22 - QPointF(4, -4), QString(QChar('X' + i)));
	}
}

void drawHandle(QPainter& p, const Gizmo& gizmo, const QPointF& center)
{
	const bool active = gizmo.activeAxis() == constants::AXIS_COUNT;

	if (gizmo.mode() == GizmoMode::Scale)
	{
		p.setPen(QPen(QColor(0, 0, 0, 120), 1.5));
		p.setBrush(active ? QColor(255, 255, 255) : QColor(200, 200, 200));
		p.drawRoundedRect(QRectF(center - QPointF(7, 7), QSizeF(14, 14)), 3, 3);
		return;
	}
	p.setBrush(active ? QColor(255, 255, 255, 90) : QColor(255, 255, 255, 40));
	p.setPen(QPen(active ? QColor(255, 255, 255) : QColor(220, 220, 220), 1.6));
	p.drawEllipse(center, 8.0, 8.0);
	p.setPen(Qt::NoPen);
	p.setBrush(TEXT);
	p.drawEllipse(center, 2.5, 2.5);
}

void drawDragText(QPainter& p, const QString& text, const QPointF& at)
{
	QFont f = p.font();
	f.setBold(false);
	p.setFont(f);
	const QRectF box = QRectF(p.fontMetrics().boundingRect(text)).adjusted(-7, -4, 7, 4).translated(at);
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(20, 20, 20, 220));
	p.drawRoundedRect(box, 4, 4);
	p.setPen(TEXT);
	p.drawText(at, text);
}

void drawBoneTitle(QPainter& p, const QString& text, const QPointF& bone)
{
	const QRectF box = QRectF(p.fontMetrics().boundingRect(text)).adjusted(-8, -4, 8, 4);
	const QRectF r(bone + QPointF(14, -box.height() - 6), box.size());
	p.setPen(QPen(QColor(70, 70, 70), 1));
	p.setBrush(QColor(28, 28, 28, 235));
	p.drawRoundedRect(r, 5, 5);
	p.setPen(TEXT);
	p.drawText(r, Qt::AlignCenter, text);
}

}

void ui::painter::drawLightGlow(
	QPainter& p,
	const SceneObject& obj,
	const QMatrix4x4& matrix,
	const ViewportCamera& camera,
	const QSize& size)
{
	const QMatrix4x4 view = camera.view();
	const QVector3D right(view(0, 0), view(0, 1), view(0, 2));

	p.save();
	p.setPen(Qt::NoPen);

	for (const DffAtomic& a : std::as_const(obj.clump->atomics))
	{
		if (a.geometry < 0 || a.geometry >= obj.clump->geometries.size() || a.frame < 0 || a.frame >= obj.world.size())
		{
			continue;
		}
		for (const DffLight& l : obj.clump->geometries[a.geometry].lights)
		{
			const QVector3D world = matrix.map(obj.world[a.frame].map(l.position));
			QPointF center, edge;

			if (!camera.project(world, size, center)
				|| !camera.project(world + right * (l.coronaSize * 0.5f), size, edge))
			{
				continue;
			}
			const qreal radius = QLineF(center, edge).length();

			if (radius < 1.0)
			{
				continue;
			}
			QColor c = l.color;
			c.setAlpha(255);
			QColor mid = c;
			mid.setAlpha(90);
			QColor fade = c;
			fade.setAlpha(0);

			QRadialGradient gradient(center, radius);
			gradient.setColorAt(0.0, QColor(255, 255, 255, 255));
			gradient.setColorAt(0.12, c);
			gradient.setColorAt(0.35, mid);
			gradient.setColorAt(1.0, fade);
			p.setBrush(gradient);
			p.drawEllipse(center, radius, radius);
		}
	}
	p.restore();
}

void ui::painter::drawBones(
	QPainter& p,
	const PoseController& pose,
	const ViewportCamera& camera,
	const QSize& size,
	int currentBone,
	int hoverBone)
{
	const DffClump& clump = *pose.clump();
	const auto& world = pose.world();

	p.setPen(QPen(QColor(255, 255, 255, 38), 1.2));

	for (int i = 0; i < clump.boneFrames.size(); ++i)
	{
		const int f = clump.boneFrames[i];

		if (f < 0)
		{
			continue;
		}
		const int parent = clump.frames[f].parent;

		if (parent < 0 || !clump.boneFrames.contains(parent))
		{
			continue;
		}
		QPointF a, b;

		if (camera.project(world[f].column(3).toVector3D(), size, a)
			&& camera.project(world[parent].column(3).toVector3D(), size, b))
		{
			p.drawLine(a, b);
		}
	}
	for (int bone = 1; bone <= constants::MAX_BONE_COUNT; ++bone)
	{
		QPointF s;

		if (!pose.hasBone(bone) || !camera.project(pose.boneMatrix(bone).column(3).toVector3D(), size, s))
		{
			continue;
		}
		const bool hover = bone == hoverBone;
		const bool current = bone == currentBone;

		if (current)
		{
			p.setPen(Qt::NoPen);
			p.setBrush(QColor(ACCENT.red(), ACCENT.green(), ACCENT.blue(), 70));
			p.drawEllipse(s, 9.0, 9.0);
		}
		const qreal r = hover ? 5.5 : current ? 5.0 : 3.6;

		p.setPen(QPen(QColor(20, 20, 20, 200), 1.6));
		p.setBrush(hover ? QColor(255, 255, 255) : current ? ACCENT : QColor(210, 210, 210, 220));
		p.drawEllipse(s, r, r);

		if (hover)
		{
			p.setPen(QPen(ACCENT, 1.6));
			p.setBrush(Qt::NoBrush);
			p.drawEllipse(s, r + 3.0, r + 3.0);
		}
	}
	QPointF s;

	if (hoverBone > 0 && camera.project(pose.boneMatrix(hoverBone).column(3).toVector3D(), size, s))
	{
		drawBoneTitle(p, Lang::getBoneName(hoverBone), s);
	}
}

void ui::painter::drawGizmo(
	QPainter& p,
	const Gizmo& gizmo,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size,
	const QPoint& mousePos)
{
	QPointF center;

	if (!camera.project(frame.origin, size, center))
	{
		return;
	}
	if (gizmo.mode() == GizmoMode::Rotate)
	{
		drawRings(p, gizmo, frame, camera, size, center);
	}
	else
	{
		drawArrows(p, gizmo, frame, camera, size, center);
		drawHandle(p, gizmo, center);
	}
	if (gizmo.dragAxis() >= 0 && !gizmo.dragText().isEmpty())
	{
		drawDragText(p, gizmo.dragText(), QPointF(mousePos) + QPointF(16, -10));
	}
}

void ui::painter::drawMessage(QPainter& p, const QString& message, const QSize& size)
{
	p.save();

	QFont f = p.font();

	f.setPointSizeF(f.pointSizeF() + 2);
	p.setFont(f);

	const QRectF box = QRectF(p.fontMetrics().boundingRect(message)).adjusted(-18, -10, 18, 10);
	const QRectF r(QPointF((size.width() - box.width()) / 2, size.height() * 0.42), box.size());

	p.setPen(QPen(QColor(70, 70, 70), 1));
	p.setBrush(QColor(32, 32, 32, 230));
	p.drawRoundedRect(r, 8, 8);
	p.setPen(QColor(210, 210, 210));
	p.drawText(r, Qt::AlignCenter, message);
	p.restore();
}

void ui::painter::drawHint(QPainter& p, const QStaticText& hint, const QSize& size)
{
	p.setPen(QColor(200, 200, 210, 160));
	p.drawStaticText(QPointF(8, size.height() - 22 + (18 - p.fontMetrics().height()) / 2.0), hint);
}
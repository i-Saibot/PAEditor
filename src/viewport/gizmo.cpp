#include "viewport/gizmo.h"

#include <QLineF>
#include <QtMath>

#include <cmath>


namespace
{

constexpr float PIXELS = 72.0f;
constexpr float ROTATE_DEG_PER_PIXEL = 0.5f;

qreal distanceToSegment(const QPointF& p, const QPointF& a, const QPointF& b)
{
	const QPointF ab = b - a;
	const qreal len2 = QPointF::dotProduct(ab, ab);

	if (len2 < 1e-6)
	{
		return QLineF(p, a).length();
	}
	const qreal t = qBound(0.0, QPointF::dotProduct(p - a, ab) / len2, 1.0);
	return QLineF(p, a + ab * t).length();
}

QMatrix4x4 rotationMatrix(const QVector3D& angles)
{
	QMatrix4x4 m;
	m.rotate(angles.x(), 1, 0, 0);
	m.rotate(angles.y(), 0, 1, 0);
	m.rotate(angles.z(), 0, 0, 1);
	return m;
}

QVector3D eulerXYZ(const QMatrix4x4& m)
{
	const float sb = qBound(-1.0f, m(0, 2), 1.0f);
	const float b = std::asin(sb);
	float a, c;

	if (std::abs(sb) < 0.9999f)
	{
		a = std::atan2(-m(1, 2), m(2, 2));
		c = std::atan2(-m(0, 1), m(0, 0));
	}
	else
	{
		a = std::atan2(m(2, 1), m(1, 1));
		c = 0.0f;
	}
	return QVector3D(qRadiansToDegrees(a), qRadiansToDegrees(b), qRadiansToDegrees(c));
}

QString number(float value, int precision)
{
	return QStringLiteral("%1").arg(double(value), 0, 'f', precision);
}

}

GizmoMode Gizmo::mode() const
{
	return m_mode;
}

void Gizmo::setMode(GizmoMode mode)
{
	m_mode = mode;
	m_hoverAxis = -1;
}

void Gizmo::reset()
{
	m_dragAxis = -1;
	m_hoverAxis = -1;
}

int Gizmo::hoverAxis() const
{
	return m_hoverAxis;
}

int Gizmo::dragAxis() const
{
	return m_dragAxis;
}

int Gizmo::activeAxis() const
{
	return m_dragAxis >= 0 ? m_dragAxis : m_hoverAxis;
}

const QString& Gizmo::dragText() const
{
	return m_dragText;
}

bool Gizmo::setHoverAxis(int axis)
{
	if (axis == m_hoverAxis)
	{
		return false;
	}
	m_hoverAxis = axis;
	return true;
}

GizmoFrame Gizmo::frame(const AttachSlot& slot, const QMatrix4x4& bone, const ViewportCamera& camera, int height) const
{
	GizmoFrame result;
	result.origin = (bone * attachLocalMatrix(slot)).column(3).toVector3D();

	QMatrix4x4 axes = bone;

	if (m_mode != Translate)
	{
		axes.translate(slot.offset);
		axes *= rotationMatrix(slot.rotation);
	}
	for (int i = 0; i < 3; ++i)
	{
		result.dirs[i] = axes.column(i).toVector3D().normalized();
	}
	const QVector4D viewPos = camera.view() * QVector4D(result.origin, 1.0f);

	result.length = PIXELS * camera.worldPerPixel(qMax(0.05f, -viewPos.z()), height);
	return result;
}

void Gizmo::ringBasis(const QVector3D& axis, QVector3D& u, QVector3D& v)
{
	const QVector3D helper = qAbs(axis.z()) < 0.9f ? QVector3D(0, 0, 1) : QVector3D(1, 0, 0);

	u = QVector3D::crossProduct(helper, axis).normalized();
	v = QVector3D::crossProduct(axis, u).normalized();
}

int Gizmo::axisAt(
	const QPointF& pos,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size,
	float* ringT) const
{
	QPointF so;

	if (!camera.project(frame.origin, size, so))
	{
		return -1;
	}
	if (m_mode == Rotate)
	{
		return ringAt(pos, frame, camera, size, ringT);
	}
	if (QLineF(pos, so).length() < 10.0)
	{
		return constants::AXIS_COUNT;
	}
	int best = -1;
	qreal bestDist = 9.0;

	for (int i = 0; i < 3; ++i)
	{
		QPointF se;

		if (!camera.project(frame.origin + frame.dirs[i] * frame.length, size, se))
		{
			continue;
		}
		const QPointF axis = se - so;
		const qreal l = std::hypot(axis.x(), axis.y());
		const QPointF tip = l > 1.0 ? se + axis / l * 12.0 : se;
		const qreal dist = distanceToSegment(pos, so, tip);

		if (dist < bestDist)
		{
			bestDist = dist;
			best = i;
		}
	}
	return best;
}

int Gizmo::ringAt(
	const QPointF& pos,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size,
	float* ringT) const
{
	const float r = frame.length * RING_RADIUS;
	int best = -1;
	qreal bestDist = 9.0;

	for (int i = 0; i < 3; ++i)
	{
		QVector3D u, v;
		ringBasis(frame.dirs[i], u, v);

		QPointF prev;
		bool hasPrev = false;

		for (int k = 0; k <= RING_SEGMENTS; ++k)
		{
			const float t = float(k) / RING_SEGMENTS * 2.0f * float(M_PI);
			QPointF cur;

			if (!camera.project(frame.origin + (u * std::cos(t) + v * std::sin(t)) * r, size, cur))
			{
				hasPrev = false;
				continue;
			}
			if (hasPrev)
			{
				const qreal dist = distanceToSegment(pos, prev, cur);

				if (dist < bestDist)
				{
					bestDist = dist;
					best = i;

					if (ringT)
					{
						*ringT = t;
					}
				}
			}
			prev = cur;
			hasPrev = true;
		}
	}
	return best;
}

void Gizmo::beginDrag(const QPointF& pos, const GizmoFrame& frame, const ViewportCamera& camera, const QSize& size)
{
	m_dragAxis = axisAt(pos, frame, camera, size, &m_ringT);
	m_rotDirValid = false;
	m_dragText.clear();
}

void Gizmo::endDrag()
{
	m_dragAxis = -1;
}

bool Gizmo::drag(
	const QPoint& delta,
	AttachSlot& slot,
	const QMatrix4x4& bone,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size)
{
	if (m_dragAxis < 0)
	{
		return false;
	}
	if (m_mode == Translate && m_dragAxis == constants::AXIS_COUNT)
	{
		dragMove(delta, slot, bone, frame, camera, size);
		return true;
	}
	if (m_mode == Scale && m_dragAxis == constants::AXIS_COUNT)
	{
		dragUniformScale(delta, slot);
		return true;
	}
	if (m_mode == Rotate)
	{
		dragRotate(delta, slot, frame, camera, size);
		return true;
	}
	return dragAlongAxis(delta, slot, frame, camera, size);
}

void Gizmo::dragMove(
	const QPoint& delta,
	AttachSlot& slot,
	const QMatrix4x4& bone,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size)
{
	const QMatrix4x4 view = camera.view();
	const QVector3D right(view(0, 0), view(0, 1), view(0, 2));
	const QVector3D up(view(1, 0), view(1, 1), view(1, 2));
	const float depth = qMax(0.05f, -view.map(frame.origin).z());
	const QVector3D worldDelta = (right * float(delta.x()) - up * float(delta.y()))* camera.worldPerPixel(depth, size.height());

	slot.offset += bone.inverted().mapVector(worldDelta);
	m_dragText = QStringLiteral(
		"%1  %2  %3")
		.arg(number(slot.offset.x(), 4),
		number(slot.offset.y(), 4),
		number(slot.offset.z(), 4));
}

void Gizmo::dragUniformScale(const QPoint& delta, AttachSlot& slot)
{
	const float factor = qMax(0.05f, 1.0f + float(delta.x() - delta.y()) * 0.006f);
	QVector3D scale = slot.scale * factor;

	for (int k = 0; k < 3; ++k)
	{
		scale[k] = qMax(0.01f, scale[k]);
	}
	slot.scale = scale;
	m_dragText = QStringLiteral("×%1").arg(number(scale.x(), 3));
}

void Gizmo::dragRotate(
	const QPoint& delta,
	AttachSlot& slot,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size)
{
	if (!m_rotDirValid)
	{
		QVector3D u, v;
		ringBasis(frame.dirs[m_dragAxis], u, v);

		const float r = frame.length * RING_RADIUS;
		const QVector3D p = frame.origin + (u * std::cos(m_ringT) + v * std::sin(m_ringT)) * r;
		const QVector3D tangent = (v * std::cos(m_ringT) - u * std::sin(m_ringT)) * r;

		QPointF sp, st;
		m_rotDir = QPointF(1, 0);

		if (camera.project(p, size, sp) && camera.project(p + tangent * 0.01f, size, st))
		{
			const QPointF dir = st - sp;
			const qreal l = std::hypot(dir.x(), dir.y());

			if (l > 1e-4)
			{
				m_rotDir = dir / l;
			}
		}
		m_rotDirValid = true;
		m_rotStart = rotationMatrix(slot.rotation);
		m_rotAccum = 0.0f;
	}
	m_rotAccum += float(QPointF::dotProduct(QPointF(delta), m_rotDir)) * ROTATE_DEG_PER_PIXEL;

	QMatrix4x4 r = m_rotStart;
	r.rotate(m_rotAccum, m_dragAxis == 0 ? 1.0f : 0.0f, m_dragAxis == 1 ? 1.0f : 0.0f, m_dragAxis == 2 ? 1.0f : 0.0f);
	slot.rotation = eulerXYZ(r);

	m_dragText = QStringLiteral("%1  %2%3°")
		.arg(QChar('X' + m_dragAxis))
		.arg(m_rotAccum >= 0 ? QStringLiteral("+") : QString(),
		number(m_rotAccum, 2)
	);
}

bool Gizmo::dragAlongAxis(
	const QPoint& delta,
	AttachSlot& slot,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size)
{
	QPointF so, se;

	if (!camera.project(frame.origin, size, so)
		|| !camera.project(frame.origin + frame.dirs[m_dragAxis] * frame.length, size, se))
	{
		return false;
	}
	const QPointF axis = se - so;
	const qreal screenLen = std::hypot(axis.x(), axis.y());

	if (screenLen < 2.0)
	{
		return false;
	}
	const float amount = float(QPointF::dotProduct(QPointF(delta), axis / screenLen) / screenLen);

	if (m_mode == Translate)
	{
		QVector3D offset = slot.offset;

		offset[m_dragAxis] += amount * frame.length;
		slot.offset = offset;
		m_dragText = QStringLiteral("%1  %2").arg(QChar('X' + m_dragAxis)).arg(number(offset[m_dragAxis], 4));
	}
	else
	{
		QVector3D scale = slot.scale;

		scale[m_dragAxis] = qMax(0.01f, scale[m_dragAxis] + amount);
		slot.scale = scale;
		m_dragText = QStringLiteral("%1  ×%2").arg(QChar('X' + m_dragAxis)).arg(number(scale[m_dragAxis], 3));
	}
	return true;
}
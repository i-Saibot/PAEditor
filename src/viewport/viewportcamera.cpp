#include "viewport/viewportcamera.h"

#include <QtMath>


namespace
{
	

constexpr float FOV = 45.0f;
constexpr float DEFAULT_DISTANCE = 4.6f;
constexpr float MAX_RANGE = 12.0f;
constexpr float CENTER_HEIGHT = 0.95f;
constexpr float MAX_PITCH = 89.0f;
constexpr float ORBIT_DEG_PER_PIXEL = 0.4f;

}

void ViewportCamera::setPreset(Preset preset)
{
	switch (preset)
	{
		case Front:
		{
			m_yaw = 90.0f;
			m_pitch = 8.0f;
			break;
		}
		case Back:
		{
			m_yaw = -90.0f;
			m_pitch = 8.0f;
			break;
		}
		case Left:
		{
			m_yaw = 180.0f;
			m_pitch = 8.0f;
			break;
		}
		case Right:
		{
			m_yaw = 0.0f;
			m_pitch = 8.0f;
			break;
		}
		case Top:
		{
			m_yaw = 90.0f;
			m_pitch = MAX_PITCH;
			break;
		}
		case Bottom:
		{
			m_yaw = 90.0f;
			m_pitch = -MAX_PITCH;
			break;
		}
	}
	m_distance = DEFAULT_DISTANCE;
	m_target = center();
}

void ViewportCamera::fitGround(float z, bool moveGround)
{
	if (moveGround)
	{
		const float shift = z - m_groundZ;
		m_groundZ = z;

		if (m_placed)
		{
			m_target.setZ(m_target.z() + shift);
		}
	}
	if (!m_placed)
	{
		m_target = center();
		m_placed = true;
	}
}

void ViewportCamera::orbit(const QPoint& delta)
{
	m_yaw -= delta.x() * ORBIT_DEG_PER_PIXEL;
	m_pitch = qBound(-MAX_PITCH, m_pitch + delta.y() * ORBIT_DEG_PER_PIXEL, MAX_PITCH);
}

void ViewportCamera::look(const QPoint& delta, float degreesPerPixel)
{
	const QVector3D position = eye();
	m_yaw -= delta.x() * degreesPerPixel;
	m_pitch = qBound(-MAX_PITCH, m_pitch + delta.y() * degreesPerPixel, MAX_PITCH);
	m_target = position - offsetDir() * m_distance;
}

void ViewportCamera::pan(const QPoint& delta)
{
	const QMatrix4x4 inv = view().inverted();
	const QVector3D right = inv.column(0).toVector3D();
	const QVector3D up = inv.column(1).toVector3D();
	const float k = qMax(0.3f, (eye() - center()).length()) * 0.0016f;
	m_target += (-right * delta.x() + up * delta.y()) * k;
	clamp();
}

void ViewportCamera::zoom(float steps)
{
	const float step = qBound(0.04f, (eye() - center()).length() * 0.12f, 3.0f);
	m_target += forward() * (steps * step);
	clamp();
}

void ViewportCamera::move(const QVector3D& direction, float distance)
{
	m_target += direction.normalized() * distance;
	clamp();
}

void ViewportCamera::orbitAroundCharacter()
{
	const QVector3D position = eye();
	const QVector3D dirForward = forward();
	float z = position.z();
	const float horiz = dirForward.x() * dirForward.x() + dirForward.y() * dirForward.y();

	if (horiz > 1e-4f)
	{
		const float t = -(position.x() * dirForward.x() + position.y() * dirForward.y()) / horiz;

		if (t > 0.0f)
		{
			z = position.z() + dirForward.z() * t;
		}
	}
	z = qBound(m_groundZ + 0.1f, z, m_groundZ + 2.0f);

	const QVector3D pivot(0.0f, 0.0f, z);
	const QVector3D offset = position - pivot;
	const float dist = offset.length();

	if (dist < 0.05f)
	{
		return;
	}
	m_target = pivot;
	m_distance = qBound(0.3f, dist, MAX_RANGE);

	const QVector3D dir = offset / dist;
	m_pitch = qBound(-MAX_PITCH, float(qRadiansToDegrees(qAsin(qBound(-1.0f, dir.z(), 1.0f)))), MAX_PITCH);
	m_yaw = float(qRadiansToDegrees(qAtan2(dir.y(), dir.x())));
}

float ViewportCamera::groundZ() const
{
	return m_groundZ;
}

QVector3D ViewportCamera::forward() const
{
	return -offsetDir();
}

QVector3D ViewportCamera::eye() const
{
	return m_target + offsetDir() * m_distance;
}

QMatrix4x4 ViewportCamera::view() const
{
	QMatrix4x4 v;
	v.lookAt(eye(), m_target, QVector3D(0, 0, 1));
	return v;
}

QMatrix4x4 ViewportCamera::projection(const QSize& size) const
{
	QMatrix4x4 p;
	p.perspective(FOV, float(size.width()) / float(qMax(1, size.height())), 0.05f, 200.0f);
	return p;
}

bool ViewportCamera::project(const QVector3D& p, const QSize& size, QPointF& out) const
{
	const QVector4D clip = projection(size) * view() * QVector4D(p, 1.0f);

	if (clip.w() <= 0.0001f)
	{
		return false;
	}
	const float x = clip.x() / clip.w(), y = clip.y() / clip.w();
	out = QPointF((x * 0.5f + 0.5f) * size.width(), (0.5f - y * 0.5f) * size.height());
	return true;
}

float ViewportCamera::worldPerPixel(float depth, int height) const
{
	return 2.0f * depth * std::tan(qDegreesToRadians(FOV) * 0.5f) / float(qMax(1, height));
}

QVector3D ViewportCamera::offsetDir() const
{
	const float yaw = qDegreesToRadians(m_yaw);
	const float pitch = qDegreesToRadians(m_pitch);
	return QVector3D(qCos(pitch) * qCos(yaw), qCos(pitch) * qSin(yaw), qSin(pitch));
}

QVector3D ViewportCamera::center() const
{
	return QVector3D(0.0f, 0.0f, m_groundZ + CENTER_HEIGHT);
}

void ViewportCamera::clamp()
{
	const QVector3D position = eye();
	const QVector3D offset = position - center();
	const float len = offset.length();

	if (len > MAX_RANGE)
	{
		m_target += center() + offset / len * MAX_RANGE - position;
	}
}
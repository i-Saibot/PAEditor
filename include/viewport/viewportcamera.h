#pragma once

#include <QMatrix4x4>
#include <QPoint>
#include <QPointF>
#include <QSize>
#include <QVector3D>


class ViewportCamera
{
public:
	enum Preset
	{
		Front,
		Back,
		Left,
		Right,
		Top,
		Bottom
	};
	void setPreset(Preset preset);
	void fitGround(float z, bool moveGround);

	void orbit(const QPoint& delta);
	void look(const QPoint& delta, float degreesPerPixel);
	void pan(const QPoint& delta);
	void zoom(float steps);
	void move(const QVector3D& direction, float distance);
	void orbitAroundCharacter();

	float groundZ() const;
	QVector3D forward() const;
	QVector3D eye() const;
	QMatrix4x4 view() const;
	QMatrix4x4 projection(const QSize& size) const;
	bool project(const QVector3D& p, const QSize& size, QPointF& out) const;
	float worldPerPixel(float depth, int height) const;

private:
	QVector3D offsetDir() const;
	QVector3D center() const;
	void clamp();

	QVector3D m_target{ 0, 0, 0 };
	float m_yaw = 90.0f;
	float m_pitch = 10.0f;
	float m_distance = 4.6f;
	float m_groundZ = -1.0f;
	bool m_placed = false;
};
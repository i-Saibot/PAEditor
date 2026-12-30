#pragma once

#include "attach/attachments.h"
#include "viewport/viewportcamera.h"

#include <QMatrix4x4>
#include <QPointF>
#include <QString>


struct GizmoFrame
{
	QVector3D origin;
	QVector3D dirs[3];
	float length = 0.0f;
};

enum GizmoMode
{
	Translate,
	Rotate,
	Scale
};

class Gizmo
{
public:
	static constexpr int RING_SEGMENTS = 72;
	static constexpr float RING_RADIUS = 0.85f;

	GizmoMode mode() const;
	void setMode(GizmoMode mode);
	void reset();

	int hoverAxis() const;
	int dragAxis() const;
	int activeAxis() const;
	const QString& dragText() const;
	bool setHoverAxis(int axis);

	GizmoFrame frame(const AttachSlot& slot, const QMatrix4x4& bone, const ViewportCamera& camera, int height) const;

	int axisAt(
		const QPointF& pos,
		const GizmoFrame& frame,
		const ViewportCamera& camera,
		const QSize& size,
		float* ringT = nullptr
	) const;

	void beginDrag(const QPointF& pos, const GizmoFrame& frame, const ViewportCamera& camera, const QSize& size);
	void endDrag();

	bool drag(
		const QPoint& delta,
		AttachSlot& slot,
		const QMatrix4x4& bone,
		const GizmoFrame& frame,
		const ViewportCamera& camera,
		const QSize& size
	);
	static void ringBasis(const QVector3D& axis, QVector3D& u, QVector3D& v);

private:
	int ringAt(
		const QPointF& pos,
		const GizmoFrame& frame,
		const ViewportCamera& camera,
		const QSize& size,
		float* ringT
	) const;

	void dragMove(
		const QPoint& delta,
		AttachSlot& slot,
		const QMatrix4x4& bone,
		const GizmoFrame& frame,
		const ViewportCamera& camera,
		const QSize& size
	);
	void dragUniformScale(const QPoint& delta, AttachSlot& slot);

	void dragRotate(
		const QPoint& delta,
		AttachSlot& slot,
		const GizmoFrame& frame,
		const ViewportCamera& camera,
		const QSize& size
	);
	bool dragAlongAxis(
		const QPoint& delta,
		AttachSlot& slot,
		const GizmoFrame& frame,
		const ViewportCamera& camera,
		const QSize& size
	);
	GizmoMode m_mode = Translate;
	int m_hoverAxis = -1;
	int m_dragAxis = -1;
	float m_ringT = 0.0f;
	QString m_dragText;
	QPointF m_rotDir{ 1, 0 };
	bool m_rotDirValid = false;
	QMatrix4x4 m_rotStart;
	float m_rotAccum = 0.0f;
};
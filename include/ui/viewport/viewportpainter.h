#pragma once

#include "viewport/gizmo.h"
#include "viewport/posecontroller.h"
#include "viewport/scenerenderer.h"

#include <QPoint>

class QPainter;
class QStaticText;

namespace ui::painter
{

void drawLightGlow(
	QPainter& p,
	const SceneObject& obj,
	const QMatrix4x4& matrix,
	const ViewportCamera& camera,
	const QSize& size
);
void drawBones(
	QPainter& p,
	const PoseController& pose,
	const ViewportCamera& camera,
	const QSize& size,
	int currentBone,
	int hoverBone
);
void drawGizmo(
	QPainter& p,
	const Gizmo& gizmo,
	const GizmoFrame& frame,
	const ViewportCamera& camera,
	const QSize& size,
	const QPoint& mousePos
);
void drawMessage(QPainter& p, const QString& message, const QSize& size);
void drawHint(QPainter& p, const QStaticText& hint, const QSize& size);

}
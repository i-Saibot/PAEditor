#pragma once

#include "attach/attachments.h"
#include "viewport/gizmo.h"
#include "viewport/posecontroller.h"
#include "viewport/scenerenderer.h"
#include "viewport/viewportcamera.h"
#include "ui/viewport/flylook.h"

#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QSet>
#include <QTimer>

#include <array>
#include <memory>


class GameData;

namespace ui
{

class GizmoBar;

class Viewport : public QOpenGLWidget
{
	Q_OBJECT

public:
	enum ViewPreset
	{
		Front,
		Back,
		Left,
		Right,
		Top,
		Bottom
	};
	explicit Viewport(QWidget* parent = nullptr);
	~Viewport() override;

	void setGameData(GameData* data);
	bool setSkin(int id, QString* error = nullptr);

	void setShowBones(bool on);
	void setShowGrid(bool on);
	void resetCamera();
	void setView(ViewPreset view);
	void setBottomOverlay(QWidget* w);
	void setRightOverlay(QWidget* w);
	void setMessage(const QString& text);
	void setSceneVisible(bool visible);
	void setFlySpeed(float metersPerSecond);
	void setLookSensitivity(float degreesPerPixel);

	void setAnimation(std::shared_ptr<IfpLibrary> lib, int index);
	void setBasePose(std::shared_ptr<IfpLibrary> lib, int index);
	void setPlaying(bool on);
	bool isPlaying() const;
	void setSpeed(float speed);
	void setTime(float time);
	void setInPlace(bool on);
	float duration() const;

	void setSlots(const std::array<AttachSlot, constants::MAX_ATTACH_SLOTS>& items);
	void setSelectedSlot(int index);
	void setGizmoMode(GizmoMode mode);
	GizmoMode gizmoMode() const;
	bool isEditing() const;
	void endEdit(bool apply);
	QString objectError(int model) const;

signals:
	void boneHovered(const QString& name);
	void animationTimeChanged(float time, float duration);
	void slotEdited(int index, const AttachSlot& slot);
	void slotEditFinished(int index);
	void boneClicked(int sampBone);
	void slotClicked(int index, bool additive);
	void emptyClicked();
	void gizmoModeChanged(GizmoMode mode);
	void editStarted();
	void editFinished(bool apply);
	void deleteRequested();

protected:
	void initializeGL() override;
	void paintGL() override;

	void mousePressEvent(QMouseEvent* e) override;
	void mouseMoveEvent(QMouseEvent* e) override;
	void mouseReleaseEvent(QMouseEvent* e) override;
	void wheelEvent(QWheelEvent* e) override;
	void leaveEvent(QEvent* e) override;
	void keyPressEvent(QKeyEvent* e) override;
	void keyReleaseEvent(QKeyEvent* e) override;
	void focusOutEvent(QFocusEvent* e) override;
	void resizeEvent(QResizeEvent* e) override;

private:
	void setupFrameTimers();
	bool isAnimating() const;
	bool needsContinuousFrames() const;
	void tick();
	void applyFly();
	void refreshPose();
	void updateSkinning();
	void drawScene();
	void drawOverlay();

	bool hasSelectedModel() const;
	bool gizmoFrame(GizmoFrame& frame) const;
	void updateModeButtons();
	void updateGizmoBar();
	void layoutOverlays();

	void beginFly(const QPoint& globalPos);
	void finishDrag();
	void hoverAt(const QPoint& pos);
	int boneAt(const QPoint& pos) const;
	int slotAt(const QPoint& pos) const;
	static int layoutIndependentKey(const QKeyEvent* e);

	GameData* m_data = nullptr;
	SceneRenderer m_renderer;
	PoseController m_pose;
	ViewportCamera m_camera;
	Gizmo m_gizmo;
	FlyLook m_fly;

	QString m_txdName;
	bool m_sceneDirty = false;
	bool m_poseDirty = false;
	bool m_fitPending = false;
	bool m_groundPending = false;

	bool m_playing = true;
	bool m_appActive = true;
	QElapsedTimer m_clock;
	QTimer m_frameTimer;
	QElapsedTimer m_frameClock;
	QElapsedTimer m_timeSignal;

	std::array<AttachSlot, constants::MAX_ATTACH_SLOTS> m_slots;
	int m_selected = 0;
	bool m_editing = false;

	GizmoBar* m_gizmoBar = nullptr;
	QWidget* m_bottomOverlay = nullptr;
	QWidget* m_rightOverlay = nullptr;

	bool m_sceneVisible = true;
	bool m_showBones = false;
	bool m_showGrid = true;
	int m_hoverBone = -1;
	QString m_message;

	float m_flySpeed = 2.0f;
	float m_lookSensitivity = 0.12f;
	QSet<int> m_flyKeys;
	QElapsedTimer m_flyClock;

	QPoint m_lastMouse;
	QPoint m_pressPos;
	Qt::MouseButton m_dragButton = Qt::NoButton;
	bool m_orbitPivoted = false;
};

}
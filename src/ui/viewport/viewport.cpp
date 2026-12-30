#include "ui/viewport/viewport.h"
#include "ui/viewport/gizmobar.h"
#include "ui/viewport/viewportpainter.h"
#include "gamedata.h"
#include "languages.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <cfloat>

#include <windows.h>


namespace
{
	
constexpr qint64 FRAME_INTERVAL_MS = 16;
constexpr qint64 TIME_SIGNAL_MS = 66;
constexpr int CLICK_TOLERANCE = 4;

const int FLY_KEYS[] =
{
	Qt::Key_W,
	Qt::Key_A,
	Qt::Key_S,
	Qt::Key_D,
	Qt::Key_Q,
	Qt::Key_E
};

}

ui::Viewport::Viewport(QWidget* parent) : QOpenGLWidget(parent) , m_fly([this] { update(); })
{
	setMouseTracking(true);
	setFocusPolicy(Qt::StrongFocus);

	m_gizmoBar = new GizmoBar(this);
	connect(m_gizmoBar, &GizmoBar::editClicked, this, [this] { setGizmoMode(gizmoMode()); });
	connect(m_gizmoBar, &GizmoBar::modeClicked, this, [this](int mode) { setGizmoMode(GizmoMode(mode)); });
	connect(m_gizmoBar, &GizmoBar::applyClicked, this, [this] { endEdit(true); });
	connect(m_gizmoBar, &GizmoBar::cancelClicked, this, [this] { endEdit(false); });
	m_gizmoBar->hide();

	updateModeButtons();
	setupFrameTimers();
}

ui::Viewport::~Viewport()
{
	makeCurrent();
	m_renderer.release();
	doneCurrent();
}

void ui::Viewport::setupFrameTimers()
{
	m_frameTimer.setSingleShot(true);
	m_frameTimer.setTimerType(Qt::PreciseTimer);

	connect(&m_frameTimer, &QTimer::timeout, this, [this]
		{
			if (needsContinuousFrames())
			{
				update();
			}
		});
	connect(this, &QOpenGLWidget::frameSwapped, this, [this]
		{
			if (!needsContinuousFrames() || m_frameTimer.isActive())
			{
				return;
			}
			const qint64 left = FRAME_INTERVAL_MS - m_frameClock.elapsed();

			if (left <= 0)
			{
				update();
			}
			else
			{
				m_frameTimer.start(int(left));
			}
		});
	connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state)
		{
			const bool active = state == Qt::ApplicationActive;

			if (active == m_appActive)
			{
				return;
			}
			m_appActive = active;

			if (isAnimating())
			{
				m_clock.restart();
			}
			update();
		});
}

void ui::Viewport::setGameData(GameData* data)
{
	m_data = data;
	m_renderer.setGameData(data);
}

bool ui::Viewport::setSkin(int id, QString* error)
{
	if (!m_data)
	{
		return false;
	}
	QString model, txd;

	if (!m_data->skinModel(id, model, txd, error))
	{
		return false;
	}
	auto clump = m_data->clump(model, error);

	if (!clump)
	{
		return false;
	}
	m_pose.setClump(clump);
	m_txdName = txd;
	m_hoverBone = -1;
	m_sceneDirty = true;
	m_fitPending = true;
	m_groundPending = true;
	refreshPose();
	return true;
}

void ui::Viewport::setShowBones(bool on)
{
	m_showBones = on;
	update();
}

void ui::Viewport::setShowGrid(bool on)
{
	m_showGrid = on;
	update();
}

void ui::Viewport::resetCamera()
{
	setView(Front);
}

void ui::Viewport::setView(ViewPreset view)
{
	m_camera.setPreset(ViewportCamera::Preset(view));
	update();
}

void ui::Viewport::setAnimation(std::shared_ptr<IfpLibrary> lib, int index)
{
	m_pose.setAnimation(std::move(lib), index);
	m_fitPending = true;
	refreshPose();
	setPlaying(m_playing);
	emit animationTimeChanged(m_pose.time(), duration());
}

void ui::Viewport::setBasePose(std::shared_ptr<IfpLibrary> lib, int index)
{
	m_pose.setBasePose(std::move(lib), index);
	m_fitPending = true;
	m_groundPending = true;
	refreshPose();
}

void ui::Viewport::setPlaying(bool on)
{
	m_playing = on;

	if (isAnimating())
	{
		m_clock.restart();
		update();
	}
	else if (!on)
	{
		emit animationTimeChanged(m_pose.time(), duration());
	}
}

bool ui::Viewport::isPlaying() const
{
	return m_playing;
}

void ui::Viewport::setSpeed(float speed)
{
	m_pose.setSpeed(speed);
}

void ui::Viewport::setTime(float time)
{
	m_pose.setTime(time);
	refreshPose();
	emit animationTimeChanged(m_pose.time(), duration());
}

void ui::Viewport::setInPlace(bool on)
{
	m_pose.setInPlace(on);
	refreshPose();
}

float ui::Viewport::duration() const
{
	return m_pose.duration();
}

void ui::Viewport::setSlots(const std::array<AttachSlot, constants::MAX_ATTACH_SLOTS>& items)
{
	m_slots = items;
	updateGizmoBar();
	update();
}

void ui::Viewport::setSelectedSlot(int index)
{
	index = qBound(-1, index, constants::MAX_ATTACH_SLOTS - 1);

	if (m_editing && index != m_selected)
	{
		endEdit(true);
	}
	m_selected = index;
	updateGizmoBar();
	update();
}

void ui::Viewport::setGizmoMode(GizmoMode mode)
{
	m_gizmo.setMode(mode);

	if (!m_editing && hasSelectedModel())
	{
		m_editing = true;
		setFocus(Qt::OtherFocusReason);
		emit editStarted();
	}
	updateModeButtons();
	updateGizmoBar();
	update();
}

GizmoMode ui::Viewport::gizmoMode() const
{
	return GizmoMode(m_gizmo.mode());
}

bool ui::Viewport::isEditing() const
{
	return m_editing;
}

void ui::Viewport::endEdit(bool apply)
{
	if (!m_editing)
	{
		return;
	}
	m_editing = false;
	m_gizmo.reset();

	updateModeButtons();
	updateGizmoBar();
	update();
	emit editFinished(apply);
}

QString ui::Viewport::objectError(int model) const
{
	const SceneObject* obj = m_renderer.find(model);
	return obj ? obj->error : QString();
}

bool ui::Viewport::isAnimating() const
{
	return m_playing && m_pose.hasAnimation() && m_sceneVisible && m_appActive;
}

bool ui::Viewport::needsContinuousFrames() const
{
	return isAnimating() || (m_dragButton == Qt::RightButton && !m_flyKeys.isEmpty());
}

void ui::Viewport::tick()
{
	m_pose.advance(qMin(0.1f, m_clock.restart() / 1000.0f));
	refreshPose();

	if (!m_timeSignal.isValid() || m_timeSignal.elapsed() >= TIME_SIGNAL_MS)
	{
		m_timeSignal.restart();
		emit animationTimeChanged(m_pose.time(), duration());
	}
}

void ui::Viewport::applyFly()
{
	const float dt = qMin(0.05f, m_flyClock.restart() / 1000.0f);
	const QPoint look = m_fly.take();

	if (!look.isNull())
	{
		m_camera.look(look, m_lookSensitivity);
	}
	if (m_flyKeys.isEmpty())
	{
		return;
	}
	const QVector3D up(0, 0, 1);
	const QVector3D forward = m_camera.forward();
	const QVector3D right = QVector3D::crossProduct(forward, up).normalized();
	QVector3D move;

	if (m_flyKeys.contains(Qt::Key_W))
	{
		move += forward;
	}
	if (m_flyKeys.contains(Qt::Key_S))
	{
		move -= forward;
	}
	if (m_flyKeys.contains(Qt::Key_D))
	{
		move += right;
	}
	if (m_flyKeys.contains(Qt::Key_A))
	{
		move -= right;
	}
	if (m_flyKeys.contains(Qt::Key_E))
	{
		move += up;
	}
	if (m_flyKeys.contains(Qt::Key_Q))
	{
		move -= up;
	}
	if (move.isNull())
	{
		return;
	}
	const bool fast = QGuiApplication::queryKeyboardModifiers() & Qt::ShiftModifier;
	m_camera.move(move, m_flySpeed * (fast ? 3.0f : 1.0f) * dt);
}

void ui::Viewport::refreshPose()
{
	if (m_pose.apply())
	{
		m_poseDirty = true;
		update();
	}
}

void ui::Viewport::updateSkinning()
{
	m_poseDirty = false;

	if (!m_pose.clump())
	{
		return;
	}
	const float minZ = m_renderer.updateSkinning(*m_pose.clump(), m_pose.world(), m_fitPending);

	if (m_fitPending && minZ != FLT_MAX)
	{
		m_fitPending = false;
		m_camera.fitGround(minZ, m_groundPending);
		m_groundPending = false;
	}
}

void ui::Viewport::initializeGL()
{
	m_renderer.initialize();
}

void ui::Viewport::paintGL()
{
	m_frameClock.restart();

	if (isAnimating())
	{
		tick();
	}
	if (m_dragButton == Qt::RightButton)
	{
		applyFly();
	}
	if (m_sceneDirty)
	{
		m_sceneDirty = false;
		m_renderer.setPed(m_pose.clump(), m_txdName);
		m_poseDirty = true;
	}
	if (m_poseDirty)
	{
		updateSkinning();
	}
	drawScene();
	drawOverlay();
}

void ui::Viewport::drawScene()
{
	SceneFrame frame;
	frame.projection = m_camera.projection(size());
	frame.view = m_camera.view();
	frame.groundZ = m_camera.groundZ();
	frame.showGrid = m_showGrid;
	frame.showScene = m_sceneVisible;
	frame.pedWorld = m_pose.world();

	for (const AttachSlot& s : m_slots)
	{
		if (s.hasModel())
		{
			frame.items.append({ s.model, m_pose.slotMatrix(s),{ s.color1, s.color2 } });
		}
	}
	m_renderer.draw(frame);
}

void ui::Viewport::drawOverlay()
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);

	for (const AttachSlot& s : m_slots)
	{
		if (!m_sceneVisible || !s.hasModel())
		{
			continue;
		}
		const SceneObject* obj = m_renderer.find(s.model);

		if (obj && obj->clump && obj->hasLights)
		{
			painter::drawLightGlow(p, *obj, m_pose.slotMatrix(s), m_camera, size());
		}
	}
	if (m_showBones && m_pose.clump() && m_sceneVisible)
	{
		const bool used = m_selected >= 0 && m_slots[static_cast<size_t>(m_selected)].used;
		painter::drawBones(p, m_pose, m_camera, size(), used ? m_slots[static_cast<size_t>(m_selected)].bone : -1, m_hoverBone);
	}
	GizmoFrame frame;

	if (gizmoFrame(frame))
	{
		painter::drawGizmo(p, m_gizmo, frame, m_camera, size(), m_lastMouse);
	}
	if (!m_message.isEmpty())
	{
		painter::drawMessage(p, m_message, size());
	}
}

bool ui::Viewport::hasSelectedModel() const
{
	return m_selected >= 0 && m_slots[static_cast<size_t>(m_selected)].hasModel();
}

bool ui::Viewport::gizmoFrame(GizmoFrame& frame) const
{
	if (!m_editing || !m_pose.clump() || !hasSelectedModel())
	{
		return false;
	}
	const AttachSlot& s = m_slots[static_cast<size_t>(m_selected)];
	frame = m_gizmo.frame(s, m_pose.boneMatrix(s.bone), m_camera, height());
	return true;
}

void ui::Viewport::updateModeButtons()
{
	m_gizmoBar->setState(m_editing, int(m_gizmo.mode()));
}

void ui::Viewport::updateGizmoBar()
{
	const bool visible = hasSelectedModel();

	if (!visible && m_editing)
	{
		endEdit(true);
		return;
	}
	m_gizmoBar->setVisible(visible);

	if (visible)
	{
		m_gizmoBar->layout()->activate();
		m_gizmoBar->adjustSize();
		m_gizmoBar->move((width() - m_gizmoBar->width()) / 2, 12);
		m_gizmoBar->raise();
	}
}

void ui::Viewport::resizeEvent(QResizeEvent* e)
{
	QOpenGLWidget::resizeEvent(e);
	updateGizmoBar();
	layoutOverlays();
}

int ui::Viewport::boneAt(const QPoint& pos) const
{
	if (!m_pose.clump() || !m_showBones || !m_sceneVisible)
	{
		return -1;
	}
	int best = -1;
	qreal bestDist = 12.0;

	for (int b = 1; b <= constants::MAX_BONE_COUNT; ++b)
	{
		QPointF s;

		if (!m_pose.hasBone(b) || !m_camera.project(m_pose.boneMatrix(b).column(3).toVector3D(), size(), s))
		{
			continue;
		}
		const qreal d = QLineF(s, QPointF(pos)).length();

		if (d < bestDist)
		{
			bestDist = d;
			best = b;
		}
	}
	return best;
}

int ui::Viewport::slotAt(const QPoint& pos) const
{
	int best = -1;
	qreal bestArea = 1e12;

	for (int i = 0; i < constants::MAX_ATTACH_SLOTS; ++i)
	{
		const AttachSlot& s = m_slots[static_cast<size_t>(i)];
		const SceneObject* obj = s.hasModel() ? m_renderer.find(s.model) : nullptr;

		if (!obj || !obj->clump)
		{
			continue;
		}
		const QMatrix4x4 m = m_pose.slotMatrix(s);
		QRectF rect;
		bool any = false;

		for (int c = 0; c < 8; ++c)
		{
			const QVector3D corner((c & 1) ?
				obj->bmax.x() : obj->bmin.x(), (c & 2) ?
				obj->bmax.y() : obj->bmin.y(), (c & 4) ?
				obj->bmax.z() : obj->bmin.z());

			QPointF sp;

			if (!m_camera.project(m.map(corner), size(), sp))
			{
				continue;
			}
			rect = any ? rect.united(QRectF(sp, QSizeF(1, 1))) : QRectF(sp, QSizeF(1, 1));
			any = true;
		}
		rect.adjust(-4, -4, 4, 4);
		const qreal area = rect.width() * rect.height();

		if (any && rect.contains(pos) && area < bestArea)
		{
			bestArea = area;
			best = i;
		}
	}
	return best;
}

void ui::Viewport::mousePressEvent(QMouseEvent* e)
{
	setFocus(Qt::MouseFocusReason);

	if (m_dragButton != Qt::NoButton && !(e->buttons() & m_dragButton))
	{
		finishDrag();
	}
	if (m_dragButton != Qt::NoButton)
	{
		return;
	}
	m_lastMouse = e->pos();
	m_pressPos = e->pos();
	m_dragButton = e->button();
	m_gizmo.endDrag();

	if (e->button() == Qt::LeftButton)
	{
		m_orbitPivoted = false;
		GizmoFrame frame;

		if (gizmoFrame(frame))
		{
			m_gizmo.beginDrag(e->pos(), frame, m_camera, size());
		}
	}
	else if (e->button() == Qt::RightButton)
	{
		beginFly(e->globalPosition().toPoint());
	}
}

void ui::Viewport::beginFly(const QPoint& globalPos)
{
	m_flyKeys.clear();

	for (int key : FLY_KEYS)
	{
		if (GetAsyncKeyState(key) & 0x8000)
		{
			m_flyKeys.insert(key);
		}
	}
	m_flyClock.restart();

	if (!m_flyKeys.isEmpty())
	{
		update();
	}
	m_fly.begin(this, globalPos);
}

void ui::Viewport::finishDrag()
{
	if (m_dragButton == Qt::RightButton)
	{
		m_flyKeys.clear();
		m_fly.end();
		unsetCursor();
	}
	m_gizmo.endDrag();
	m_dragButton = Qt::NoButton;
	update();
}

void ui::Viewport::mouseMoveEvent(QMouseEvent* e)
{
	if (m_dragButton != Qt::NoButton && !(e->buttons() & m_dragButton))
	{
		if (m_gizmo.dragAxis() >= 0)
		{
			emit slotEditFinished(m_selected);
		}
		finishDrag();
		return;
	}
	if (m_dragButton == Qt::RightButton)
	{
		m_fly.move(this, e->globalPosition().toPoint());
		return;
	}
	const QPoint delta = e->pos() - m_lastMouse;
	m_lastMouse = e->pos();

	if (m_dragButton == Qt::LeftButton && m_gizmo.dragAxis() >= 0)
	{
		GizmoFrame frame;

		if (gizmoFrame(frame))
		{
			AttachSlot& s = m_slots[size_t(m_selected)];

			if (m_gizmo.drag(delta, s, m_pose.boneMatrix(s.bone), frame, m_camera, size()))
			{
				emit slotEdited(m_selected, s);
				update();
			}
		}
	}
	else if (m_dragButton == Qt::LeftButton)
	{
		if (!m_orbitPivoted)
		{
			m_orbitPivoted = true;
			m_camera.orbitAroundCharacter();
		}
		m_camera.orbit(delta);
		update();
	}
	else if (m_dragButton == Qt::MiddleButton)
	{
		m_camera.pan(delta);
		update();
	}
	else
	{
		hoverAt(e->pos());
	}
}

void ui::Viewport::hoverAt(const QPoint& pos)
{
	GizmoFrame frame;
	const int axis = gizmoFrame(frame) ? m_gizmo.axisAt(pos, frame, m_camera, size()) : -1;
	const int bone = axis < 0 ? boneAt(pos) : -1;
	const bool axisChanged = m_gizmo.setHoverAxis(axis);

	if (axisChanged || bone != m_hoverBone)
	{
		m_hoverBone = bone;
		emit boneHovered(bone > 0 ? Lang::getBoneName(bone) : QString());
		update();
	}
}

void ui::Viewport::mouseReleaseEvent(QMouseEvent* e)
{
	if (e->button() != m_dragButton)
	{
		return;
	}
	const bool click = (e->pos() - m_pressPos).manhattanLength() <= CLICK_TOLERANCE;

	if (m_gizmo.dragAxis() >= 0)
	{
		emit slotEditFinished(m_selected);
	}
	else if (e->button() == Qt::LeftButton && click)
	{
		const int bone = boneAt(e->pos());

		if (bone > 0)
		{
			emit boneClicked(bone);
		}
		else
		{
			const int slot = slotAt(e->pos());
			const bool additive = e->modifiers() & Qt::ControlModifier;

			if (slot >= 0)
			{
				emit slotClicked(slot, additive);
			}
			else if (!m_editing && !additive)
			{
				emit emptyClicked();
			}
		}
	}
	finishDrag();
}

void ui::Viewport::wheelEvent(QWheelEvent* e)
{
	m_camera.zoom(e->angleDelta().y() / 120.0f);
	update();
}

void ui::Viewport::leaveEvent(QEvent*)
{
	if (m_hoverBone >= 0 || m_gizmo.hoverAxis() >= 0)
	{
		m_hoverBone = -1;
		m_gizmo.setHoverAxis(-1);
		update();
	}
}

void ui::Viewport::focusOutEvent(QFocusEvent* e)
{
	m_flyKeys.clear();

	if (m_dragButton != Qt::NoButton && !(QGuiApplication::mouseButtons() & m_dragButton))
	{
		finishDrag();
	}
	QOpenGLWidget::focusOutEvent(e);
}

int ui::Viewport::layoutIndependentKey(const QKeyEvent* e)
{
	const quint32 vk = e->nativeVirtualKey();

	if (vk >= 'A' && vk <= 'Z')
	{
		return int(vk);
	}
	return e->key();
}

void ui::Viewport::keyPressEvent(QKeyEvent* e)
{
	const int key = layoutIndependentKey(e);

	if (m_dragButton == Qt::RightButton)
	{
		if (std::find(std::begin(FLY_KEYS), std::end(FLY_KEYS), key) != std::end(FLY_KEYS))
		{
			if (!e->isAutoRepeat())
			{
				if (m_flyKeys.isEmpty())
				{
					m_flyClock.restart();
				}
				m_flyKeys.insert(key);
			}
			update();
			return;
		}
		if (key == Qt::Key_Shift)
		{
			return;
		}
	}
	switch (key)
	{
		case Qt::Key_1:
		case Qt::Key_W:
		{
			if (m_editing)
			{
				setGizmoMode(Translate);
			}
			break;
		}
		case Qt::Key_2:
		case Qt::Key_E:
		{
			if (m_editing)
			{
				setGizmoMode(Rotate);
			}
			break;
		}
		case Qt::Key_3:
		case Qt::Key_R:
		{
			if (m_editing)
			{
				setGizmoMode(Scale);
			}
			break;
		}
		case Qt::Key_Return:
		case Qt::Key_Enter:
		{
			endEdit(true);
			break;
		}
		case Qt::Key_Escape:
		{
			endEdit(false);
			break;
		}
		case Qt::Key_Delete:
		{
			if (!m_editing)
			{
				emit deleteRequested();
			}
			break;
		}
		default:QOpenGLWidget::keyPressEvent(e);
	}
}

void ui::Viewport::keyReleaseEvent(QKeyEvent* e)
{
	if (!e->isAutoRepeat())
	{
		m_flyKeys.remove(layoutIndependentKey(e));
	}
	QOpenGLWidget::keyReleaseEvent(e);
}

void ui::Viewport::setBottomOverlay(QWidget* w)
{
	m_bottomOverlay = w;

	if (w)
	{
		w->setAttribute(Qt::WA_NoMousePropagation);
	}
	layoutOverlays();
}

void ui::Viewport::setRightOverlay(QWidget* w)
{
	m_rightOverlay = w;

	if (w)
	{
		w->setAttribute(Qt::WA_NoMousePropagation);
	}
	layoutOverlays();
}

void ui::Viewport::setSceneVisible(bool visible)
{
	if (m_sceneVisible == visible)
	{
		return;
	}
	m_sceneVisible = visible;

	if (!visible)
	{
		endEdit(true);
		m_hoverBone = -1;
	}
	else
	{
		setPlaying(m_playing);
	}
	layoutOverlays();
	update();
}

void ui::Viewport::setFlySpeed(float metersPerSecond)
{
	m_flySpeed = metersPerSecond;
}

void ui::Viewport::setLookSensitivity(float degreesPerPixel)
{
	m_lookSensitivity = degreesPerPixel;
}

void ui::Viewport::setMessage(const QString& text)
{
	m_message = text;
	update();
}

void ui::Viewport::layoutOverlays()
{
	if (m_rightOverlay)
	{
		m_rightOverlay->adjustSize();
		m_rightOverlay->move(width() - m_rightOverlay->width() - 12, (height() - m_rightOverlay->height()) / 2);
		m_rightOverlay->raise();
		m_rightOverlay->setVisible(m_sceneVisible);
	}
	if (m_bottomOverlay)
	{
		m_bottomOverlay->adjustSize();
		m_bottomOverlay->move((width() - m_bottomOverlay->width()) / 2, height() - m_bottomOverlay->height() - 34);
		m_bottomOverlay->raise();
		m_bottomOverlay->setVisible(m_sceneVisible);
	}
}
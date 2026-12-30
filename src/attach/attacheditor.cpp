#include "attach/attacheditor.h"

#include <QJsonDocument>
#include <algorithm>


namespace
{
	
constexpr int HISTORY_LIMIT = 200;
constexpr int COMMIT_DELAY_MS = 350;
constexpr float MIN_SCALE = 0.01f;

bool isSlot(int index)
{
	return index >= 0 && index < constants::MAX_ATTACH_SLOTS;
}

}

AttachEditor::AttachEditor(PaeStorage& storage, QObject* parent) : QObject(parent), m_storage(storage)
{
	m_commitTimer.setSingleShot(true);
	m_commitTimer.setInterval(COMMIT_DELAY_MS);
	connect(&m_commitTimer, &QTimer::timeout, this, &AttachEditor::commit);
}

bool AttachEditor::hasProject() const
{
	return !m_name.isEmpty();
}

const QString& AttachEditor::name() const
{
	return m_name;
}

const AttachProject& AttachEditor::project() const
{
	return m_project;
}

int AttachEditor::current() const
{
	return m_current;
}

const QList<int>& AttachEditor::selection() const
{
	return m_selection;
}

AttachSlot AttachEditor::currentSlot() const
{
	return isSlot(m_current) ? m_project.items[size_t(m_current)] : AttachSlot();
}

QList<int> AttachEditor::editTargets() const
{
	QList<int> targets;

	for (int i : m_selection)
	{
		if (isSlot(i) && m_project.items[size_t(i)].used)
		{
			targets << i;
		}
	}
	if (currentSlot().used && !targets.contains(m_current))
	{
		targets.prepend(m_current);
	}
	return targets;
}

bool AttachEditor::canUndo() const
{
	return m_historyPos > 0;
}

bool AttachEditor::canRedo() const
{
	return m_historyPos + 1 < m_history.size();
}

void AttachEditor::open(const QString& name, const AttachProject& project)
{
	commit();

	m_name = name;
	m_project = project;
	m_current = -1;
	m_selection.clear();
	m_history.clear();
	m_historyPos = -1;

	commit();
	emit skinRestored(m_project.skin);
	emit animationRestored(m_project.animation);
	emit changed();
}

void AttachEditor::close()
{
	if (!hasProject())
	{
		return;
	}
	commit();

	m_name.clear();
	m_project.items = {};
	m_project.animation = constants::INVALID_ANIMATION_ID;
	m_current = -1;
	m_selection.clear();
	m_history.clear();
	m_historyPos = -1;

	emit animationRestored(m_project.animation);
	emit changed();
}

void AttachEditor::select(const QList<int>& selection, int current)
{
	m_selection = selection;

	if (m_selection.isEmpty())
	{
		m_current = -1;
	}
	else if (m_selection.contains(current))
	{
		m_current = current;
	}
	else if (!m_selection.contains(m_current))
	{
		m_current = m_selection.first();
	}
	emit selectionChanged();
}

void AttachEditor::setCurrent(int slot)
{
	if (!isSlot(slot) || !m_project.items[size_t(slot)].used)
	{
		m_current = -1;
		m_selection.clear();
	}
	else
	{
		m_current = slot;

		if (!m_selection.contains(slot))
		{
			m_selection = { slot };
		}
	}
	emit changed();
}

void AttachEditor::toggle(int slot)
{
	if (m_selection.removeAll(slot) > 0)
	{
		if (m_current == slot)
		{
			m_current = m_selection.isEmpty() ? -1 : m_selection.last();
		}
	}
	else
	{
		m_selection.append(slot);
		m_current = slot;
	}
	std::sort(m_selection.begin(), m_selection.end());
	emit changed();
}

void AttachEditor::applyEdit(int slot, const AttachSlot& before, const AttachSlot& after)
{
	if (!hasProject() || !isSlot(slot))
	{
		return;
	}
	m_project.items[size_t(slot)] = after;

	const QVector3D dOffset = after.offset - before.offset;
	const QVector3D dRotation = after.rotation - before.rotation;
	const QVector3D dScale = after.scale - before.scale;

	for (int i : editTargets())
	{
		if (i == slot)
		{
			continue;
		}
		AttachSlot& s = m_project.items[size_t(i)];
		s.offset += dOffset;
		s.rotation += dRotation;
		s.scale += dScale;

		for (int k = 0; k < 3; ++k)
		{
			s.scale[k] = qMax(MIN_SCALE, s.scale[k]);
		}
	}
	emit edited(before.model != after.model || before.bone != after.bone || before.note != after.note);
	scheduleCommit();
}

bool AttachEditor::moveToBone(int bone)
{
	const AttachSlot before = currentSlot();

	if (!hasProject() || !before.used || before.bone == bone)
	{
		return false;
	}
	AttachSlot after = before;
	after.bone = bone;
	after.offset = QVector3D();
	applyEdit(m_current, before, after);
	return true;
}

bool AttachEditor::add()
{
	const int free = m_project.freeSlot();

	if (!hasProject() || free < 0)
	{
		return false;
	}
	AttachSlot slot;
	slot.used = true;
	insert(free, slot);
	return true;
}

bool AttachEditor::duplicate()
{
	const AttachSlot source = currentSlot();
	const int free = m_project.freeSlot();

	if (!source.used || free < 0)
	{
		return false;
	}
	insert(free, source);
	return true;
}

void AttachEditor::removeSelected()
{
	for (int i : editTargets())
	{
		m_project.items[size_t(i)] = AttachSlot();
	}
	m_selection.clear();
	m_current = -1;
	refreshAndSchedule();
}

void AttachEditor::removeAll()
{
	m_project.items = {};
	m_selection.clear();
	m_current = -1;
	refreshAndSchedule();
}

void AttachEditor::replaceCurrent(const AttachSlot& slot)
{
	if (isSlot(m_current))
	{
		insert(m_current, slot);
	}
}

void AttachEditor::setNote(const QString& note)
{
	const AttachSlot before = currentSlot();

	if (!before.used)
	{
		return;
	}
	AttachSlot after = before;
	after.note = note.trimmed().left(constants::MAX_NOTE_LENGTH);
	applyEdit(m_current, before, after);
}

void AttachEditor::setColor(int which, quint32 argb)
{
	for (int i : editTargets())
	{
		AttachSlot& s = m_project.items[size_t(i)];
		(which == 0 ? s.color1 : s.color2) = argb;
	}
	emit edited(false);
	scheduleCommit();
}

AttachEditor::Items AttachEditor::symmetryPreview(int target, SymmetryType type) const
{
	Items items = m_project.items;
	AttachSlot slot = makeSymmetric(currentSlot(), type);
	slot.note.clear();
	items[size_t(target)] = slot;
	return items;
}

void AttachEditor::addSymmetric(int target, SymmetryType type, const QString& note)
{
	AttachSlot slot = makeSymmetric(currentSlot(), type);
	slot.note = note;
	insert(target, slot);
}

void AttachEditor::setSkin(int id)
{
	if (m_project.skin == id)
	{
		return;
	}
	m_project.skin = id;
	scheduleCommit();
	emit edited(false);
}

void AttachEditor::setAnimation(int index)
{
	if (m_project.animation == index)
	{
		return;
	}
	m_project.animation = index;
	scheduleCommit();
}

void AttachEditor::beginViewportEdit()
{
	m_snapshot = m_project.items;
	m_viewportEdit = true;
}

void AttachEditor::finishViewportEdit(bool apply)
{
	m_viewportEdit = false;

	if (!apply)
	{
		m_project.items = m_snapshot;
		emit changed();
	}
	commit();
}

void AttachEditor::commit()
{
	m_commitTimer.stop();

	if (!hasProject())
	{
		return;
	}
	const QByteArray state = QJsonDocument(m_project.toPaeJson()).toJson(QJsonDocument::Compact);

	if (m_historyPos >= 0 && m_history[m_historyPos] == state)
	{
		return;
	}
	m_history.resize(m_historyPos + 1);
	m_history.append(state);

	if (m_history.size() > HISTORY_LIMIT)
	{
		m_history.removeFirst();
	}
	m_historyPos = int(m_history.size()) - 1;
	m_storage.saveProject(m_name, m_project);
	emit historyChanged();
}

void AttachEditor::undo()
{
	commit();

	if (canUndo())
	{
		restore(m_history[--m_historyPos]);
	}
}

void AttachEditor::redo()
{
	if (canRedo())
	{
		restore(m_history[++m_historyPos]);
	}
}

void AttachEditor::insert(int slot, const AttachSlot& data)
{
	m_project.items[size_t(slot)] = data;
	m_current = slot;
	m_selection = { slot };
	refreshAndSchedule();
}

void AttachEditor::refreshAndSchedule()
{
	emit changed();
	scheduleCommit();
}

void AttachEditor::scheduleCommit()
{
	if (hasProject() && !m_viewportEdit)
	{
		m_commitTimer.start();
	}
}

void AttachEditor::restore(const QByteArray& state)
{
	const AttachProject project = AttachProject::fromPaeJson(QJsonDocument::fromJson(state).object());
	const bool skinChanged = project.skin != m_project.skin;
	const bool animationChanged = project.animation != m_project.animation;
	m_project = project;

	if (!currentSlot().used)
	{
		m_current = -1;
	}
	m_selection.clear();

	if (m_current >= 0)
	{
		m_selection = { m_current };
	}
	if (skinChanged)
	{
		emit skinRestored(m_project.skin);
	}
	if (animationChanged)
	{
		emit animationRestored(m_project.animation);
	}
	m_storage.saveProject(m_name, m_project);
	emit changed();
}
#pragma once

#include "storage/paestorage.h"

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QTimer>


class AttachEditor : public QObject
{
	Q_OBJECT

public:
	using Items = decltype(AttachProject::items);

	explicit AttachEditor(PaeStorage& storage, QObject* parent = nullptr);

	bool hasProject() const;
	const QString& name() const;
	const AttachProject& project() const;
	int current() const;
	const QList<int>& selection() const;
	AttachSlot currentSlot() const;
	QList<int> editTargets() const;
	bool canUndo() const;
	bool canRedo() const;

	void open(const QString& name, const AttachProject& project);
	void close();

	void select(const QList<int>& selection, int current);
	void setCurrent(int slot);
	void toggle(int slot);

	void applyEdit(int slot, const AttachSlot& before, const AttachSlot& after);
	bool moveToBone(int bone);
	bool add();
	bool duplicate();
	void removeSelected();
	void removeAll();
	void replaceCurrent(const AttachSlot& slot);
	void setNote(const QString& note);
	void setColor(int which, quint32 argb);
	Items symmetryPreview(int target, SymmetryType type) const;
	void addSymmetric(int target, SymmetryType type, const QString& note);
	void setSkin(int id);
	void setAnimation(int index);

	void beginViewportEdit();
	void finishViewportEdit(bool apply);

	void commit();
	void undo();
	void redo();

signals:
	void changed();
	void selectionChanged();
	void edited(bool listChanged);
	void historyChanged();
	void skinRestored(int id);
	void animationRestored(int index);

private:
	void insert(int slot, const AttachSlot& data);
	void refreshAndSchedule();
	void scheduleCommit();
	void restore(const QByteArray& state);

	PaeStorage& m_storage;
	AttachProject m_project;
	QString m_name;
	int m_current = -1;
	QList<int> m_selection;
	QList<QByteArray> m_history;
	int m_historyPos = -1;
	Items m_snapshot;
	bool m_viewportEdit = false;
	QTimer m_commitTimer;
};
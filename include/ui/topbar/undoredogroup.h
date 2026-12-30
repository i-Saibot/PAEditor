#pragma once

#include <QWidget>


class QToolButton;

namespace ui
{

class UndoRedoGroup : public QWidget
{
	Q_OBJECT

public:
	explicit UndoRedoGroup(QWidget* parent = nullptr);
	void setUndoEnabled(bool enabled);
	void setRedoEnabled(bool enabled);

signals:
	void undoRequested();
	void redoRequested();

private:
	QToolButton* m_undo = nullptr;
	QToolButton* m_redo = nullptr;
};

}
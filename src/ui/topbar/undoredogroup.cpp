#include "ui/topbar/undoredogroup.h"
#include "ui/topbar/topbarwidgets.h"
#include "ui/icons.h"
#include "languages.h"

#include <QHBoxLayout>
#include <QToolButton>


ui::UndoRedoGroup::UndoRedoGroup(QWidget* parent) : QWidget(parent)
{
	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(0);

	QHBoxLayout* groupLayout = nullptr;
	QWidget* group = topbar_widgets::makeGroup(this, groupLayout);

	m_undo = topbar_widgets::makeGroupButton(QString(), group);
	m_undo->setIcon(Icons::make(Icons::Kind::Undo));
	m_undo->setToolTip(Lang::getText("UNDO_TOOLTIP"));

	m_redo = topbar_widgets::makeGroupButton(QString(), group);
	m_redo->setIcon(Icons::make(Icons::Kind::Redo));
	m_redo->setToolTip(Lang::getText("REDO_TOOLTIP"));

	for (QToolButton* b : { m_undo, m_redo })
	{
		b->setToolButtonStyle(Qt::ToolButtonIconOnly);
		b->setIconSize(QSize(16, 16));
		b->setFixedWidth(34);
		groupLayout->addWidget(b);
	}
	root->addWidget(group);

	connect(m_undo, &QToolButton::clicked, this, &UndoRedoGroup::undoRequested);
	connect(m_redo, &QToolButton::clicked, this, &UndoRedoGroup::redoRequested);

	m_undo->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Z));
	m_redo->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Y));
}

void ui::UndoRedoGroup::setUndoEnabled(bool enabled)
{
	m_undo->setEnabled(enabled);
}

void ui::UndoRedoGroup::setRedoEnabled(bool enabled)
{
	m_redo->setEnabled(enabled);
}
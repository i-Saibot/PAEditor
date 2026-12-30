#include "ui/topbar/topbar.h"
#include "ui/topbar/topbarwidgets.h"
#include "ui/topbar/undoredogroup.h"
#include "ui/topbar/updatebutton.h"
#include "ui/topbar/languagebutton.h"
#include "ui/icons.h"
#include "languages.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>


namespace
{

QHBoxLayout* createNameProject(ui::TopBar* owner)
{
	auto* title = new QHBoxLayout;
	title->setContentsMargins(0, 0, 0, 0);
	title->setSpacing(0);

	auto* accent = new QLabel(QStringLiteral("PAE"), owner);
	accent->setObjectName(QStringLiteral("TopBarAppTitleAccent"));

	auto* rest = new QLabel(QStringLiteral("ditor"), owner);
	rest->setObjectName(QStringLiteral("TopBarAppTitle"));

	title->addWidget(accent);
	title->addWidget(rest);
	return title;
}

QWidget* createMenuProject(ui::TopBar* owner, QPushButton*& exportButton)
{
	QHBoxLayout* fileLayout = nullptr;
	QWidget* fileGroup = ui::topbar_widgets::makeGroup(owner, fileLayout);

	auto* projectButton = ui::topbar_widgets::makeMenuButton(
		ui::Icons::Kind::Folder,
		Lang::getText("PROJECT"),
		fileGroup
	);
	auto* menu = new QMenu(projectButton);

	projectButton->setMenu(menu);
	projectButton->setPopupMode(QToolButton::InstantPopup);

	menu->addAction(Lang::getText("CREATE_MENU"), owner, &ui::TopBar::createRequested);
	menu->addAction(Lang::getText("LOAD_MENU"), owner, &ui::TopBar::loadRequested);
	menu->addSeparator();
	menu->addAction(Lang::getText("CLOSE_PROJECT"), owner, &ui::TopBar::closeRequested);

	fileLayout->addWidget(projectButton);

	exportButton = new QPushButton(Lang::getText("EXPORT"), fileGroup);
	exportButton->setObjectName(QStringLiteral("TopBarGroupAccent"));
	exportButton->setIcon(ui::Icons::make(ui::Icons::Kind::Export, QColor(0x1E, 0x1E, 0x1E)));
	exportButton->setFocusPolicy(Qt::NoFocus);
	exportButton->setToolTip(Lang::getText("EXPORT_TOOLTIP"));

	fileLayout->addWidget(exportButton);
	return fileGroup;
}

QFrame* createSeparator(QWidget* parent)
{
	auto* frame = new QFrame(parent);
	frame->setObjectName(QStringLiteral("TopBarSeparator"));
	frame->setFixedSize(1, 22);
	return frame;
}

}

ui::TopBar::TopBar(QWidget* parent) : QWidget(parent)
{
	setObjectName(QStringLiteral("TopBar"));
	setAttribute(Qt::WA_StyledBackground);

	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(14, 8, 14, 8);
	root->setSpacing(10);

	root->addLayout(createNameProject(this));
	root->addWidget(createSeparator(this));
	root->addWidget(createMenuProject(this, m_exportButton));
	root->addStretch();

	m_updateButton = new UpdateButton(this);
	m_languageButton = new LanguageButton(this);
	m_history = new UndoRedoGroup(this);
	
	root->addWidget(m_updateButton);
	root->addWidget(m_languageButton);
	root->addWidget(createSeparator(this));
	root->addWidget(m_history);
	
	connect(m_exportButton, &QPushButton::clicked, this, &TopBar::exportRequested);
	connect(m_history, &UndoRedoGroup::undoRequested, this, &TopBar::undoRequested);
	connect(m_history, &UndoRedoGroup::redoRequested, this, &TopBar::redoRequested);
	connect(m_updateButton, &UpdateButton::updateRequested, this, &TopBar::updateRequested);
	connect(m_languageButton, &LanguageButton::languageSelected, this, &TopBar::languageRequested);
}

QPushButton* ui::TopBar::exportButton() const
{
	return m_exportButton;
}

ui::UndoRedoGroup* ui::TopBar::history() const
{
	return m_history;
}

ui::UpdateButton* ui::TopBar::updateButton() const
{
	return m_updateButton;
}

ui::LanguageButton* ui::TopBar::languageButton() const
{
	return m_languageButton;
}
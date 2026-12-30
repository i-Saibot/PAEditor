#include "ui/viewport/gizmobar.h"
#include "ui/icons.h"
#include "languages.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QToolButton>


namespace
{

const QColor ICON_COLOR(0xE6, 0xE6, 0xE6);

QToolButton* makeToolButton(const char* objectName, const QIcon& icon, int iconSize, QWidget* parent)
{
	auto* b = new QToolButton(parent);
	b->setObjectName(QLatin1String(objectName));
	b->setIcon(icon);
	b->setIconSize(QSize(iconSize, iconSize));
	b->setFocusPolicy(Qt::NoFocus);
	return b;
}

}

ui::GizmoBar::GizmoBar(QWidget* parent) : QWidget(parent)
{
	setObjectName(QStringLiteral("GizmoBar"));
	setAttribute(Qt::WA_StyledBackground);
	setAttribute(Qt::WA_NoMousePropagation);

	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(4, 4, 4, 4);
	root->setSpacing(4);

	m_edit = makeToolButton("GizmoEdit", Icons::make(Icons::Kind::Edit, ICON_COLOR, 16), 16, this);
	m_edit->setText(Lang::getText("EDIT"));
	m_edit->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	m_edit->setToolTip(Lang::getText("EDIT_TOOLTIP"));
	root->addWidget(m_edit);

	m_modes = makeModes();
	root->addWidget(m_modes);
	m_actions = makeActions();
	root->addWidget(m_actions);

	connect(m_edit, &QToolButton::clicked, this, &GizmoBar::editClicked);
}

QWidget* ui::GizmoBar::makeModes()
{
	auto* row = new QWidget(this);
	auto* root = new QHBoxLayout(row);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(2);

	auto* group = new QButtonGroup(row);
	group->setExclusive(false);

	const char* keys[3] =
	{
		"W",
		"E",
		"R"
	};
	const QString names[3] =
	{
		Lang::getText("MOVE"),
		Lang::getText("ROTATION"),
		Lang::getText("SCALE")
	};
	const Icons::Kind icons[3] =
	{
		Icons::Kind::Move,
		Icons::Kind::Rotate,
		Icons::Kind::Scale
	};
	for (int i = 0; i < std::size(keys); ++i)
	{
		auto* b = makeToolButton("GizmoButton", Icons::make(icons[i], ICON_COLOR, 18), 18, row);
		b->setFixedSize(34, 32);
		b->setCheckable(true);
		b->setToolTip(Lang::getText("MODE_TOOLTIP").arg(names[i], QLatin1String(keys[i])).arg(i + 1));

		group->addButton(b, i);
		root->addWidget(b);
		m_modeButtons[static_cast<size_t>(i)] = b;
	}
	connect(group, &QButtonGroup::idClicked, this, &GizmoBar::modeClicked);
	return row;
}

QWidget* ui::GizmoBar::makeActions()
{
	auto* row = new QWidget(this);
	auto* root = new QHBoxLayout(row);
	root->setContentsMargins(6, 0, 0, 0);
	root->setSpacing(2);

	auto* apply = makeToolButton("GizmoApply", Icons::make(Icons::Kind::Check, Qt::white, 18), 18, row);
	apply->setFixedSize(34, 32);
	apply->setToolTip(Lang::getText("APPLY") + QStringLiteral(" — Enter"));
	root->addWidget(apply);

	auto* cancel = makeToolButton("GizmoCancel", Icons::make(Icons::Kind::Cross, ICON_COLOR, 18), 18, row);
	cancel->setFixedSize(34, 32);
	cancel->setToolTip(Lang::getText("CANCEL") + QStringLiteral(" — Esc"));
	root->addWidget(cancel);

	connect(apply, &QToolButton::clicked, this, &GizmoBar::applyClicked);
	connect(cancel, &QToolButton::clicked, this, &GizmoBar::cancelClicked);
	return row;
}

void ui::GizmoBar::setState(bool editing, int mode)
{
	for (int i = 0; i < 3; ++i)
	{
		m_modeButtons[static_cast<size_t>(i)]->setChecked(editing && i == mode);
	}
	m_edit->setVisible(!editing);
	m_modes->setVisible(editing);
	m_actions->setVisible(editing);
}
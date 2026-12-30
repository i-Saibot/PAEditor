#include "ui/sidebar.h"
#include "ui/icons.h"
#include "languages.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QToolButton>


namespace
{

struct ViewItem
{
	const char* key;
	ui::Viewport::ViewPreset view;
};

constexpr ViewItem VIEWS[] =
{
	{ "VIEW_FRONT",		ui::Viewport::Front },
	{ "VIEW_BACK",		ui::Viewport::Back },
	{ "VIEW_LEFT",		ui::Viewport::Left },
	{ "VIEW_RIGHT",		ui::Viewport::Right },
	{ "VIEW_TOP",		ui::Viewport::Top },
	{ "VIEW_BOTTOM",	ui::Viewport::Bottom }
};

QToolButton* makeSideButton(ui::Icons::Kind icon, const QString& tip, QWidget* parent)
{
	auto* b = new QToolButton(parent);
	b->setObjectName(QStringLiteral("SideBarButton"));
	b->setIcon(ui::Icons::make(icon, QColor(0xDA, 0xDA, 0xDA), 18));
	b->setIconSize(QSize(18, 18));
	b->setFixedSize(32, 30);
	b->setToolTip(tip);
	b->setFocusPolicy(Qt::NoFocus);
	return b;
}

}

ui::SideBar::SideBar(QWidget* parent) : QWidget(parent)
{
	setObjectName(QStringLiteral("SideBar"));
	setAttribute(Qt::WA_StyledBackground);

	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(6, 1, 6, 1);
	root->setSpacing(4);

	auto* bones = makeSideButton(Icons::Kind::Bones, Lang::getText("BONES"), this);
	auto* floor = makeSideButton(Icons::Kind::Floor, Lang::getText("FLOOR"), this);

	for (QToolButton* b : { bones, floor })
	{
		b->setCheckable(true);
		root->addWidget(b);
	}
	floor->setChecked(true);

	auto* viewButton = makeSideButton(Icons::Kind::ViewCube, Lang::getText("VIEW"), this);
	auto* viewMenu = new QMenu(viewButton);

	for (const ViewItem& item : VIEWS)
	{
		viewMenu->addAction(Lang::getText(item.key), this, [this, view = item.view] { emit viewRequested(view); });
	}
	viewButton->setMenu(viewMenu);
	viewButton->setPopupMode(QToolButton::InstantPopup);
	root->addWidget(viewButton);

	auto* cameraButton = makeSideButton(Icons::Kind::Camera, Lang::getText("CAMERA"), this);
	root->addWidget(cameraButton);

	connect(bones, &QToolButton::toggled, this, &SideBar::showBonesToggled);
	connect(floor, &QToolButton::toggled, this, &SideBar::showGridToggled);
	connect(cameraButton, &QToolButton::clicked, this, &SideBar::cameraRequested);
}
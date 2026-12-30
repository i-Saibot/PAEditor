#include "ui/dialogs/skinsdialog.h"
#include "ui/dialogs/dialogutils.h"
#include "ui/modelgrid/modelgrid.h"
#include "languages.h"
#include "previews.h"
#include "gamedata.h"

#include <QHBoxLayout>
#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>


ui::SkinsDialog::SkinsDialog(PreviewRenderer* previews, int current, std::function<void(int)> apply, QWidget* parent)
	: Dialog(Lang::getText("SKINS"), parent), m_previews(previews)
{
	setMinimumSize(580, 640);
	setWindowFlag(Qt::WindowMaximizeButtonHint);

	auto* tabs = new QTabWidget(this);
	tabs->setObjectName(QStringLiteral("DialogProjectTabs"));

	auto* custom = new ModelGrid(previews, PreviewRenderer::Skin, tabs);
	auto* standard = new ModelGrid(previews, PreviewRenderer::Skin, tabs);

	tabs->addTab(standard, Lang::getText("TAB_STANDARD"));
	tabs->addTab(custom, Lang::getText("TAB_MODELS"));
	tabs->tabBar()->setDrawBase(false);
	tabs->tabBar()->setExpanding(true);
	tabs->tabBar()->setDocumentMode(true);

	content()->addWidget(tabs, 1);
	content()->addWidget(makeSeparator(this));

	auto* row = new QHBoxLayout;
	row->addStretch();

	auto* close = makeButton("CLOSE", "", this);
	row->addWidget(close);

	content()->addLayout(row);

	auto* data = previews->data();
	custom->setIds(data->customSkinIds());
	standard->setIds(data->standardSkinIds());

	ModelGrid* start = custom->contains(current) ? custom
		: standard->contains(current) || custom->count() == 0 ? standard : custom;

	tabs->setCurrentWidget(start);
	start->setCurrentId(current);

	for (ModelGrid* grid : { custom, standard })
	{
		connect(grid, &ModelGrid::idClicked, this, [apply](int id) { apply(id); });
		connect(grid, &ModelGrid::idActivated, this, [this, apply](int id)
			{
				apply(id);
				accept();
			});
	}
	connect(close, &QPushButton::clicked, this, &QDialog::accept);
}

ui::SkinsDialog::~SkinsDialog()
{
	m_previews->cancelPending();
}
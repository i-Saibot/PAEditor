#include "ui/rightpanel/panelwidgets.h"
#include "ui/icons.h"
#include "languages.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>


QLabel* ui::panel_widgets::makeLabel(const QString& text, QAnyStringView objectName, QWidget* parent)
{
	auto* label = new QLabel(text, parent);
	label->setObjectName(objectName);
	return label;
}

QGridLayout* ui::panel_widgets::createGrid(QWidget* content)
{
	auto* grid = new QGridLayout(content);
	grid->setContentsMargins(0, 0, 0, 0);
	grid->setHorizontalSpacing(4);
	grid->setVerticalSpacing(8);
	grid->setColumnMinimumWidth(0, 54);
	grid->setColumnStretch(1, 1);
	grid->setColumnStretch(2, 1);
	grid->setColumnStretch(3, 1);
	return grid;
}

void ui::panel_widgets::addLabel(GridCtx& ctx, const QString& text)
{
	ctx.grid->addWidget(makeLabel(text, "Muted", ctx.parent), ctx.row, 0);
}

void ui::panel_widgets::addSeparator(GridCtx& ctx)
{
	auto* sep = new QFrame(ctx.parent);
	sep->setFrameShape(QFrame::HLine);
	sep->setObjectName(QStringLiteral("PPanelSeparator"));
	ctx.grid->addWidget(sep, ctx.row++, 0, 1, 4);
}

QPushButton* ui::panel_widgets::makeListButton(QWidget* parent, const QString& toolTip)
{
	auto* button = new QPushButton(parent);
	button->setObjectName(QStringLiteral("PPanelFieldButton"));
	button->setIcon(Icons::make(Icons::Kind::List, QColor(0xC8, 0xC8, 0xC8), 14));
	button->setIconSize(QSize(14, 14));
	button->setFixedWidth(32);
	button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
	button->setCursor(Qt::PointingHandCursor);
	button->setFocusPolicy(Qt::NoFocus);
	button->setToolTip(toolTip);
	return button;
}

void ui::panel_widgets::addModelRow(GridCtx& ctx, QSpinBox*& model, QPushButton*& objects)
{
	addLabel(ctx, Lang::getText("OBJECT"));

	model = new QSpinBox(ctx.parent);
	model->setObjectName(QStringLiteral("PPanelFieldWithButton"));
	model->setRange(0, constants::MAX_OBJECT_MODEL);
	model->setSpecialValueText(Lang::getText("NOT_SELECTED"));
	model->setKeyboardTracking(false);
	model->setButtonSymbols(QAbstractSpinBox::NoButtons);
	model->setMinimumWidth(70);

	objects = makeListButton(ctx.parent, Lang::getText("OBJECTS"));

	auto* modelRow = new QHBoxLayout;
	modelRow->setSpacing(0);
	modelRow->addWidget(model, 1);
	modelRow->addWidget(objects);
	ctx.grid->addLayout(modelRow, ctx.row++, 1, 1, 3);
}

void ui::panel_widgets::addBoneRow(GridCtx& ctx, QComboBox*& bone)
{
	addLabel(ctx, Lang::getText("BONE"));

	bone = new QComboBox(ctx.parent);
	bone->setMaxVisibleItems(constants::MAX_BONE_COUNT);

	for (int b = 1; b <= constants::MAX_BONE_COUNT; ++b)
	{
		bone->addItem(Lang::getBoneName(b), b);
	}
	ctx.grid->addWidget(bone, ctx.row++, 1, 1, 3);
}

void ui::panel_widgets::addArrayRow(
	GridCtx& ctx,
	const QString& title,
	ValueFields& fields,
	double min,
	double max,
	int decimals,
	double step)
{
	static const QString axes[3] =
	{
		QStringLiteral("X"),
		QStringLiteral("Y"),
		QStringLiteral("Z")
	};
	addLabel(ctx, title);

	for (size_t i = 0; i < fields.size(); ++i)
	{
		ValueFieldParams params;
		params.axis = axes[i];
		params.min = min;
		params.max = max;
		params.decimals = decimals;
		params.dragStep = step;
		params.parent = ctx.parent;

		fields[i] = new ValueField(params);
		ctx.grid->addWidget(fields[i], ctx.row, static_cast<int>(i) + 1);
	}
	++ctx.row;
}

void ui::panel_widgets::addColorRows(GridCtx& ctx, ColorButtons& colors, ColorListButtons& lists)
{
	for (int i = 0; i < constants::ATTACH_COLOR_COUNT; ++i)
	{
		addLabel(ctx, Lang::getText("COLOR_N").arg(i + 1));

		auto* colorButton = new QToolButton(ctx.parent);
		colorButton->setObjectName(QStringLiteral("PPanelColorButton"));
		colorButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
		colorButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		colorButton->setCursor(Qt::PointingHandCursor);

		auto* colorList = makeListButton(ctx.parent, Lang::getText("COLOR_LIST"));

		auto* colorRow = new QHBoxLayout;
		colorRow->setSpacing(0);
		colorRow->addWidget(colorButton, 1);
		colorRow->addWidget(colorList);
		ctx.grid->addLayout(colorRow, ctx.row++, 1, 1, 3);

		colors[static_cast<size_t>(i)] = colorButton;
		lists[static_cast<size_t>(i)] = colorList;
	}
}
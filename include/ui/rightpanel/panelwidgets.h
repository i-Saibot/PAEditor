#pragma once

#include "ui/rightpanel/valuefield.h"
#include "constants.h"

#include <QAnyStringView>
#include <QString>
#include <QToolButton>
#include <array>


class QWidget;
class QLabel;
class QGridLayout;
class QPushButton;
class QSpinBox;
class QComboBox;

namespace ui::panel_widgets
{

using ValueFields = std::array<ValueField*, constants::AXIS_COUNT>;
using ColorButtons = std::array<QToolButton*, constants::ATTACH_COLOR_COUNT>;

struct GridCtx
{
	QWidget* parent = nullptr;
	QGridLayout* grid = nullptr;
	int row = 0;
};

using ColorListButtons = std::array<QPushButton*, constants::ATTACH_COLOR_COUNT>;

QLabel* makeLabel(const QString& text, QAnyStringView objectName, QWidget* parent);
QGridLayout* createGrid(QWidget* content);
void addLabel(GridCtx& ctx, const QString& text);
void addSeparator(GridCtx& ctx);
QPushButton* makeListButton(QWidget* parent, const QString& toolTip);
void addModelRow(GridCtx& ctx, QSpinBox*& model, QPushButton*& objects);
void addBoneRow(GridCtx& ctx, QComboBox*& bone);

void addArrayRow(
	GridCtx& ctx,
	const QString& title,
	ValueFields& fields,
	double min,
	double max,
	int decimals,
	double step
);
void addColorRows(GridCtx& ctx, ColorButtons& colors, ColorListButtons& lists);

}
#include "ui/rightpanel/propertiespanel.h"
#include "languages.h"

#include <QComboBox>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSpinBox>
#include <QVBoxLayout>


namespace
{

constexpr int SWATCH_SIZE = 14;

void setOptionalText(QLabel* label, const QString& text)
{
	label->setText(text);
	label->setVisible(!text.isEmpty());
}

}

ui::PropertiesPanel::PropertiesPanel(QWidget* parent) : QWidget(parent)
{
	setObjectName(QStringLiteral("PropertiesPanel"));
	setAttribute(Qt::WA_StyledBackground);

	auto* root = new QVBoxLayout(this);
	root->setContentsMargins(10, 10, 10, 12);
	root->setSpacing(4);

	m_header = panel_widgets::makeLabel(Lang::getText("PROPERTIES_ATTACH_NOT_SELECTED"), "Title", this);
	root->addWidget(m_header);

	m_multi = panel_widgets::makeLabel(QString(), "Muted", this);
	m_multi->setWordWrap(true);
	root->addWidget(m_multi);
	root->addSpacing(6);

	m_content = new QWidget(this);
	root->addWidget(m_content);

	m_error = panel_widgets::makeLabel(QString(), "Error", this);
	m_error->setWordWrap(true);
	root->addWidget(m_error);
	root->addStretch();

	panel_widgets::GridCtx ctx;
	ctx.parent = m_content;
	ctx.grid = panel_widgets::createGrid(m_content);
	ctx.row = 0;

	QPushButton* objects = nullptr;
	panel_widgets::ColorListButtons colorLists{};

	addModelRow(ctx, m_model, objects);
	addBoneRow(ctx, m_bone);
	addSeparator(ctx);

	addArrayRow(ctx, Lang::getText("OFFSET"), m_offset, -100.0, 100.0, 4, 0.001);
	addArrayRow(ctx, Lang::getText("ROTATION"), m_rotation, -360.0, 360.0, 2, 0.5);
	addArrayRow(ctx, Lang::getText("SCALE"), m_scale, 0.01, 100.0, 3, 0.005);
	addSeparator(ctx);

	addColorRows(ctx, m_colors, colorLists);

	m_model->setRange(constants::MIN_CUSTOM_MODEL - 1, constants::MAX_OBJECT_MODEL);

	for (panel_widgets::ValueFields* fields : { &m_offset, &m_rotation, &m_scale })
	{
		for (ValueField* field : *fields)
		{
			connect(field, &ValueField::valueEdited, this, &PropertiesPanel::emitEdit);
		}
	}
	for (int i = 0; i < constants::ATTACH_COLOR_COUNT; ++i)
	{
		const auto idx = static_cast<size_t>(i);
		connect(m_colors[idx], &QToolButton::clicked, this, [this, i] { emit colorRequested(i); });
		connect(colorLists[idx], &QPushButton::clicked, this, [this, i] { emit colorListRequested(i); });
	}
	connect(m_model, &QSpinBox::valueChanged, this, &PropertiesPanel::emitEdit);
	connect(m_bone, &QComboBox::currentIndexChanged, this, &PropertiesPanel::emitEdit);
	connect(objects, &QPushButton::clicked, this, &PropertiesPanel::objectsRequested);

	setSlot(-1, AttachSlot(), 0);
}

void ui::PropertiesPanel::setSlot(int index, const AttachSlot& slot, int targetCount)
{
	const QScopedValueRollback<bool> guard(m_updating, true);
	m_slot = slot;

	m_header->setText(slot.used
		? Lang::getText("PROPERTIES_ATTACH_N").arg(index)
		: Lang::getText("PROPERTIES_ATTACH_NOT_SELECTED"));

	setOptionalText(m_multi, targetCount > 1 ? Lang::getText("MULTI_EDIT_N").arg(targetCount) : QString());
	m_content->setVisible(slot.used);

	m_model->setValue(slot.hasModel() ? slot.model : m_model->minimum());
	m_bone->setCurrentIndex(m_bone->findData(slot.bone));

	for (int i = 0; i < constants::AXIS_COUNT; ++i)
	{
		m_offset[static_cast<size_t>(i)]->setValue(slot.offset[i]);
		m_rotation[static_cast<size_t>(i)]->setValue(slot.rotation[i]);
		m_scale[static_cast<size_t>(i)]->setValue(slot.scale[i]);
	}
	setColorButton(m_colors[0], slot.color1);
	setColorButton(m_colors[1], slot.color2);
}

void ui::PropertiesPanel::setModelError(const QString& error)
{
	setOptionalText(m_error, error);
}

void ui::PropertiesPanel::setColorButton(QToolButton* button, quint32 argb)
{
	QPixmap swatch(SWATCH_SIZE, SWATCH_SIZE);
	swatch.fill(argb ? QColor::fromRgb(argb) : QColor(Qt::transparent));
	button->setIcon(QIcon(swatch));
	button->setText(argb ? colorToHex(argb) : Lang::getText("DEFAULT_COLOR"));
}

void ui::PropertiesPanel::emitEdit()
{
	if (m_updating || !m_slot.used)
	{
		return;
	}
	const AttachSlot before = m_slot;
	AttachSlot after = m_slot;
	after.model = m_model->value() == m_model->minimum() ? constants::INVALID_MODEL_ID : m_model->value();
	after.bone = m_bone->currentData().toInt();

	for (int i = 0; i < constants::AXIS_COUNT; ++i)
	{
		after.offset[i] = float(m_offset[static_cast<size_t>(i)]->value());
		after.rotation[i] = float(m_rotation[static_cast<size_t>(i)]->value());
		after.scale[i] = float(m_scale[static_cast<size_t>(i)]->value());
	}
	m_slot = after;
	emit edited(before, after);
}
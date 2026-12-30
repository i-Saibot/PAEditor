#include "ui/rightpanel/valuefield.h"
#include "languages.h"

#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>


ui::ValueField::ValueField(ValueFieldParams params) : QWidget(params.parent)
{
	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(2);

	m_label = new QLabel(params.axis, this);
	m_label->setObjectName(QStringLiteral("Axis") + params.axis);
	m_label->setFixedWidth(12);
	m_label->setAlignment(Qt::AlignCenter);
	root->addWidget(m_label);

	m_spin = new QDoubleSpinBox(this);
	m_spin->setObjectName(QStringLiteral("ValueSpin"));
	m_spin->setRange(params.min, params.max);
	m_spin->setDecimals(params.decimals);
	m_spin->setSingleStep(params.dragStep * 10.0);
	m_spin->setKeyboardTracking(false);
	m_spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
	m_spin->setMinimumWidth(40);
	m_spin->setToolTip(Lang::getText("DRAG_TOOLTIP"));
	root->addWidget(m_spin, 1);

	connect(m_spin, &QDoubleSpinBox::valueChanged, this, &ValueField::valueEdited);
}

double ui::ValueField::value() const
{
	return m_spin->value();
}

void ui::ValueField::setValue(double value)
{
	const QSignalBlocker block(m_spin);
	m_spin->setValue(value);
}
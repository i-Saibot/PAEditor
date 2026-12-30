#pragma once

#include <QWidget>


class QDoubleSpinBox;
class QLabel;

namespace ui
{

struct ValueFieldParams
{
	QString axis;
	double min = 0.0;
	double max = 0.0;
	int decimals = 0;
	double dragStep = 0.0;
	QWidget* parent = nullptr;
};

class ValueField : public QWidget
{
	Q_OBJECT

public:
	explicit ValueField(ValueFieldParams params);

	double value() const;
	void setValue(double value);

signals:
	void valueEdited(double value);

private:
	QLabel* m_label = nullptr;
	QDoubleSpinBox* m_spin = nullptr;
};

}
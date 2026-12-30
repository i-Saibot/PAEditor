#include "ui/cameramenu.h"
#include "languages.h"

#include <QGridLayout>
#include <QLabel>
#include <QSettings>
#include <QSlider>
#include <QWidgetAction>


ui::CameraMenu::CameraMenu(QWidget* parent) : QMenu(parent)
{
	auto* panel = new QWidget(this);
	auto* grid = new QGridLayout(panel);
	grid->setContentsMargins(12, 10, 12, 10);
	grid->setHorizontalSpacing(10);
	grid->setVerticalSpacing(8);

	m_speed = addSlider(grid, 0, "FLY_SPEED", "camera/flySpeed", 2, 100, 20);
	m_sensitivity = addSlider(grid, 1, "MOUSE_SENSITIVITY", "camera/lookSensitivity", 1, 60, 12);

	auto* speedValue = new QLabel(panel);
	speedValue->setObjectName(QStringLiteral("Muted"));
	speedValue->setMinimumWidth(56);
	grid->addWidget(speedValue, 0, 2);

	auto* sensitivityValue = new QLabel(panel);
	sensitivityValue->setObjectName(QStringLiteral("Muted"));
	grid->addWidget(sensitivityValue, 1, 2);

	const auto showSpeed = [speedValue](int v)
		{
			speedValue->setText(Lang::getText("UNIT_MPS").arg(v / 10.0, 0, 'f', 1));
		};
	const auto showSensitivity = [sensitivityValue](int v)
		{
			sensitivityValue->setText(QString::number(v / 100.0, 'f', 2));
		};
	showSpeed(m_speed->value());
	showSensitivity(m_sensitivity->value());

	connect(m_speed, &QSlider::valueChanged, this, [this, showSpeed](int v)
		{
			showSpeed(v);
			emit flySpeedChanged(v / 10.0f);
		});
	connect(m_sensitivity, &QSlider::valueChanged, this, [this, showSensitivity](int v)
		{
			showSensitivity(v);
			emit lookSensitivityChanged(v / 100.0f);
		});
	auto* action = new QWidgetAction(this);
	action->setDefaultWidget(panel);
	addAction(action);
}

void ui::CameraMenu::apply()
{
	emit flySpeedChanged(m_speed->value() / 10.0f);
	emit lookSensitivityChanged(m_sensitivity->value() / 100.0f);
}

QSlider* ui::CameraMenu::addSlider(
	QGridLayout* grid,
	int row,
	const char* titleKey,
	const char* settingsKey,
	int min,
	int max,
	int value)
{
	QWidget* panel = grid->parentWidget();

	auto* title = new QLabel(Lang::getText(titleKey), panel);
	title->setObjectName(QStringLiteral("Muted"));
	grid->addWidget(title, row, 0);

	const QString key = QLatin1String(settingsKey);

	auto* slider = new QSlider(Qt::Horizontal, panel);
	slider->setRange(min, max);
	slider->setValue(QSettings().value(key, value).toInt());
	slider->setMinimumWidth(180);
	grid->addWidget(slider, row, 1);

	connect(slider, &QSlider::valueChanged, this, [key](int v) { QSettings().setValue(key, v); });
	return slider;
}
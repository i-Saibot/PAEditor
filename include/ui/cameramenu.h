#pragma once

#include <QMenu>


class QGridLayout;
class QSlider;

namespace ui
{

class CameraMenu : public QMenu
{
	Q_OBJECT

public:
	explicit CameraMenu(QWidget* parent = nullptr);
	void apply();

signals:
	void flySpeedChanged(float metersPerSecond);
	void lookSensitivityChanged(float degreesPerPixel);

private:
	QSlider* addSlider(
		QGridLayout* grid,
		int row,
		const char* titleKey,
		const char* settingsKey,
		int min,
		int max,
		int value
	);
	QSlider* m_speed = nullptr;
	QSlider* m_sensitivity = nullptr;
};

}
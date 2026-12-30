#pragma once

#include <QWidget>


class QPushButton;
class QSlider;
class QLabel;
class QComboBox;
class QCheckBox;

namespace ui
{

class AnimationPanel : public QWidget
{
	Q_OBJECT

public:
	explicit AnimationPanel(QWidget* parent = nullptr);

	void setAnimationName(const QString& name);
	void setPlaying(bool playing);
	void setTime(float time, float duration);

signals:
	void animationRequested();
	void resetRequested();
	void playToggled();
	void seekRequested(float normalized);
	void speedChanged(float speed);
	void inPlaceToggled(bool inPlace);

private:
	QPushButton* m_animButton = nullptr;
	QPushButton* m_playButton = nullptr;
	QSlider* m_timeSlider = nullptr;
	QLabel* m_timeLabel = nullptr;
	QComboBox* m_speedCombo = nullptr;
	QCheckBox* m_inPlaceCheck = nullptr;
	bool m_sliderDragging = false;
};

}
#include "ui/animationpanel.h"
#include "ui/icons.h"
#include "languages.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>


namespace
{

constexpr int SLIDER_STEPS = 1'000;

struct SpeedItem
{
	const char* text;
	double value;
};

constexpr SpeedItem SPEEDS[] =
{
	{ "×0.25",	0.25 },
	{ "×0.5",	0.5 },
	{ "×1",		1.0 },
	{ "×2",		2.0 }
};

QLabel* makeLabel(const QString& text, const char* objectName, QWidget* parent)
{
	auto* l = new QLabel(text, parent);
	l->setObjectName(QLatin1String(objectName));
	return l;
}

}

ui::AnimationPanel::AnimationPanel(QWidget* parent) : QWidget(parent)
{
	setObjectName(QStringLiteral("AnimBottomBar"));
	setAttribute(Qt::WA_StyledBackground);

	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(10, 8, 10, 8);
	root->setSpacing(6);
	root->addWidget(makeLabel(Lang::getText("ANIMATION"), "Muted", this));

	m_animButton = new QPushButton(Lang::getText("ABSENT"), this);
	m_animButton->setMinimumWidth(170);
	root->addWidget(m_animButton);

	auto* clear = new QPushButton(Lang::getText("RESET"), this);
	root->addWidget(clear);

	m_playButton = new QPushButton(this);
	m_playButton->setIcon(Icons::make(Icons::Kind::Pause));
	m_playButton->setFixedWidth(34);
	root->addWidget(m_playButton);

	m_timeSlider = new QSlider(Qt::Horizontal, this);
	m_timeSlider->setRange(0, SLIDER_STEPS);
	m_timeSlider->setMinimumWidth(80);
	root->addWidget(m_timeSlider, 1);

	m_timeLabel = makeLabel(QStringLiteral("0.00 / 0.00"), "Muted", this);
	m_timeLabel->setMinimumWidth(76);
	root->addWidget(m_timeLabel);

	m_speedCombo = new QComboBox(this);

	for (const SpeedItem& s : SPEEDS)
	{
		m_speedCombo->addItem(QString::fromUtf8(s.text), s.value);
	}
	m_speedCombo->setCurrentIndex(2);
	root->addWidget(m_speedCombo);

	m_inPlaceCheck = new QCheckBox(Lang::getText("IN_PLACE"), this);
	m_inPlaceCheck->setChecked(true);
	root->addWidget(m_inPlaceCheck);

	connect(m_animButton, &QPushButton::clicked, this, &AnimationPanel::animationRequested);
	connect(clear, &QPushButton::clicked, this, &AnimationPanel::resetRequested);
	connect(m_playButton, &QPushButton::clicked, this, &AnimationPanel::playToggled);
	connect(m_inPlaceCheck, &QCheckBox::toggled, this, &AnimationPanel::inPlaceToggled);

	connect(m_timeSlider, &QSlider::sliderPressed, this, [this] { m_sliderDragging = true; });
	connect(m_timeSlider, &QSlider::sliderReleased, this, [this] { m_sliderDragging = false; });
	connect(m_timeSlider, &QSlider::valueChanged, this, [this](int v)
		{
			if (m_sliderDragging)
			{
				emit seekRequested(float(v) / SLIDER_STEPS);
			}
		});
	connect(m_speedCombo, &QComboBox::currentIndexChanged, this, [this]
		{
			emit speedChanged(float(m_speedCombo->currentData().toDouble()));
		});
}

void ui::AnimationPanel::setAnimationName(const QString& name)
{
	m_animButton->setText(name);
}

void ui::AnimationPanel::setPlaying(bool playing)
{
	m_playButton->setIcon(Icons::make(playing ? Icons::Kind::Pause : Icons::Kind::Play));
}

void ui::AnimationPanel::setTime(float time, float duration)
{
	m_timeLabel->setText(QStringLiteral("%1 / %2").arg(time, 0, 'f', 2).arg(duration, 0, 'f', 2));

	if (!m_sliderDragging)
	{
		const QSignalBlocker block(m_timeSlider);
		m_timeSlider->setValue(duration > 0.0f ? int(time / duration * SLIDER_STEPS) : 0);
	}
}
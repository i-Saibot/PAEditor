#include "ui/colorwidgets.h"

#include <QGuiApplication>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QScreen>


namespace
{
	
constexpr int AREA_SIZE = 220;
constexpr int HUE_WIDTH = 22;
constexpr int PREVIEW_HEIGHT = 56;
constexpr int MAX_HUE = 359;

}

ui::SvArea::SvArea(QWidget* parent) : QWidget(parent)
{
	setFixedSize(AREA_SIZE, AREA_SIZE);
	setCursor(Qt::CrossCursor);
}

void ui::SvArea::setHsv(int h, int s, int v)
{
	m_h = h;
	m_s = s;
	m_v = v;
	update();
}

void ui::SvArea::paintEvent(QPaintEvent*)
{
	QPainter p(this);

	QLinearGradient saturation(0, 0, width(), 0);
	saturation.setColorAt(0.0, Qt::white);
	saturation.setColorAt(1.0, QColor::fromHsv(m_h, 255, 255));
	p.fillRect(rect(), saturation);

	QLinearGradient value(0, 0, 0, height());
	value.setColorAt(0.0, QColor(0, 0, 0, 0));
	value.setColorAt(1.0, Qt::black);
	p.fillRect(rect(), value);

	const QPointF marker(m_s / 255.0 * (width() - 1), (255 - m_v) / 255.0 * (height() - 1));
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(QPen(Qt::black, 3));
	p.drawEllipse(marker, 6.0, 6.0);
	p.setPen(QPen(Qt::white, 1.5));
	p.drawEllipse(marker, 6.0, 6.0);
}

void ui::SvArea::mousePressEvent(QMouseEvent* e)
{
	if (e->button() == Qt::LeftButton)
	{
		pick(e->pos());
	}
}

void ui::SvArea::mouseMoveEvent(QMouseEvent* e)
{
	if (e->buttons() & Qt::LeftButton)
	{
		pick(e->pos());
	}
}

void ui::SvArea::pick(const QPoint& pos)
{
	const int s = qBound(0, pos.x() * 255 / (width() - 1), 255);
	const int v = 255 - qBound(0, pos.y() * 255 / (height() - 1), 255);

	if (changed)
	{
		changed(s, v);
	}
}

ui::HueBar::HueBar(QWidget* parent) : QWidget(parent)
{
	setFixedSize(HUE_WIDTH, AREA_SIZE);
	setCursor(Qt::PointingHandCursor);
}

void ui::HueBar::setHue(int h)
{
	m_h = h;
	update();
}

void ui::HueBar::paintEvent(QPaintEvent*)
{
	QPainter p(this);
	QLinearGradient gradient(0, 0, 0, height());

	for (int i = 0; i <= 6; ++i)
	{
		gradient.setColorAt(i / 6.0, QColor::fromHsv(qMin(i * 60, MAX_HUE), 255, 255));
	}
	p.fillRect(rect(), gradient);

	const int y = m_h * (height() - 1) / MAX_HUE;
	p.setPen(QPen(Qt::black, 4));
	p.drawLine(0, y, width(), y);
	p.setPen(QPen(Qt::white, 2));
	p.drawLine(0, y, width(), y);
}

void ui::HueBar::mousePressEvent(QMouseEvent* e)
{
	if (e->button() == Qt::LeftButton)
	{
		pick(e->pos());
	}
}

void ui::HueBar::mouseMoveEvent(QMouseEvent* e)
{
	if (e->buttons() & Qt::LeftButton)
	{
		pick(e->pos());
	}
}

void ui::HueBar::pick(const QPoint& pos)
{
	if (changed)
	{
		changed(qBound(0, pos.y() * MAX_HUE / (height() - 1), MAX_HUE));
	}
}

ui::ColorPreview::ColorPreview(QWidget* parent) : QWidget(parent)
{
	setFixedHeight(PREVIEW_HEIGHT);
}

void ui::ColorPreview::setColor(const QColor& color)
{
	m_color = color;
	update();
}

void ui::ColorPreview::paintEvent(QPaintEvent*)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(QColor(0x3D, 0x3D, 0x3D));
	p.setBrush(m_color);
	p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
}

QColor ui::grabScreenColor(const QPoint& globalPos)
{
	QScreen* screen = QGuiApplication::screenAt(globalPos);

	if (!screen)
	{
		return {};
	}
	const QPoint local = globalPos - screen->geometry().topLeft();
	const QImage image = screen->grabWindow(0, local.x(), local.y(), 1, 1).toImage();
	return image.isNull() ? QColor() : image.pixelColor(0, 0);
}
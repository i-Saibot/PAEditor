#pragma once

#include <QColor>
#include <QWidget>

#include <functional>


namespace ui
{

class SvArea : public QWidget
{
public:
	explicit SvArea(QWidget* parent = nullptr);

	std::function<void(int s, int v)> changed;
	void setHsv(int h, int s, int v);

protected:
	void paintEvent(QPaintEvent* e) override;
	void mousePressEvent(QMouseEvent* e) override;
	void mouseMoveEvent(QMouseEvent* e) override;

private:
	void pick(const QPoint& pos);

	int m_h = 0;
	int m_s = 0;
	int m_v = 255;
};

class HueBar : public QWidget
{
public:
	explicit HueBar(QWidget* parent = nullptr);

	std::function<void(int h)> changed;
	void setHue(int h);

protected:
	void paintEvent(QPaintEvent* e) override;
	void mousePressEvent(QMouseEvent* e) override;
	void mouseMoveEvent(QMouseEvent* e) override;

private:
	void pick(const QPoint& pos);

	int m_h = 0;
};

class ColorPreview : public QWidget
{
public:
	explicit ColorPreview(QWidget* parent = nullptr);

	void setColor(const QColor& color);

protected:
	void paintEvent(QPaintEvent* e) override;

private:
	QColor m_color{ Qt::white };
};

QColor grabScreenColor(const QPoint& globalPos);

}
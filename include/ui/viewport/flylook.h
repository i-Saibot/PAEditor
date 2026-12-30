#pragma once

#include <QPoint>
#include <functional>


class QWidget;

namespace ui
{

class FlyLook
{
public:
	explicit FlyLook(std::function<void()> moved);

	void begin(QWidget* widget, const QPoint& globalPos);
	void end();
	void move(const QWidget* widget, const QPoint& globalPos);
	QPoint take();

private:
	std::function<void()> m_moved;
	bool m_active = false;
	QPoint m_restore;
	QPoint m_anchor;
};

}
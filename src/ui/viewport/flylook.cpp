#include "ui/viewport/flylook.h"

#include <QCursor>
#include <QWidget>


ui::FlyLook::FlyLook(std::function<void()> moved) : m_moved(std::move(moved))
{

}

void ui::FlyLook::begin(QWidget* widget, const QPoint& globalPos)
{
	m_active = true;
	m_restore = globalPos;
	m_anchor = widget->mapToGlobal(widget->rect().center());
	widget->setCursor(Qt::BlankCursor);
	QCursor::setPos(m_anchor);
}

void ui::FlyLook::end()
{
	if (!m_active)
	{
		return;
	}
	m_active = false;
	QCursor::setPos(m_restore);
}

void ui::FlyLook::move(const QWidget*, const QPoint& globalPos)
{
	if (m_active && globalPos != m_anchor)
	{
		m_moved();
	}
}

QPoint ui::FlyLook::take()
{
	if (!m_active)
	{
		return QPoint();
	}
	const QPoint delta = QCursor::pos() - m_anchor;

	if (!delta.isNull())
	{
		QCursor::setPos(m_anchor);
	}
	return delta;
}
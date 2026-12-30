#include "ui/topbar/topbarwidgets.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QWidget>


QWidget* ui::topbar_widgets::makeGroup(QWidget* parent, QHBoxLayout*& layout)
{
	auto* g = new QWidget(parent);
	g->setObjectName(QStringLiteral("TopBarToolGroup"));
	g->setAttribute(Qt::WA_StyledBackground);

	layout = new QHBoxLayout(g);
	layout->setContentsMargins(3, 3, 3, 3);
	layout->setSpacing(2);
	return g;
}
QToolButton* ui::topbar_widgets::makeGroupButton(const QString& text, QWidget* parent)
{
	auto* b = new QToolButton(parent);
	b->setObjectName(QStringLiteral("TopBarGroupButton"));
	b->setText(text);
	b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	b->setFocusPolicy(Qt::NoFocus);
	return b;
}

QToolButton* ui::topbar_widgets::makeMenuButton(
	ui::Icons::Kind icon,
	const QString& text,
	QWidget* parent,
	QLabel** textLabel)
{
	auto* b = new QToolButton(parent);
	b->setObjectName(QStringLiteral("TopBarGroupButton"));
	b->setFocusPolicy(Qt::NoFocus);

	auto* h = new QHBoxLayout(b);
	h->setContentsMargins(10, 4, 8, 4);
	h->setSpacing(7);

	auto* iconLabel = new QLabel(b);
	iconLabel->setPixmap(Icons::make(icon).pixmap(16, 16));

	auto* label = new QLabel(text, b);
	auto* chevron = new QLabel(b);
	chevron->setPixmap(Icons::make(Icons::Kind::ChevronDown, QColor(0x9A, 0x9A, 0x9A), 14).pixmap(14, 14));

	for (QLabel* l : { iconLabel, label, chevron })
	{
		l->setAttribute(Qt::WA_TransparentForMouseEvents);
		l->setStyleSheet(QStringLiteral("background: transparent;"));
		h->addWidget(l);
	}
	b->setMinimumSize(h->sizeHint());

	if (textLabel)
	{
		*textLabel = label;
	}
	return b;
}
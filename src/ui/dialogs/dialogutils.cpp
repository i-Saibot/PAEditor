#include "ui/dialogs/dialogutils.h"
#include "languages.h"

#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QStyle>


QLabel* ui::makeLabel(const QString& text, const char* objectName, QWidget* parent)
{
	auto* l = new QLabel(text, parent);
	l->setObjectName(QLatin1String(objectName));
	return l;
}

QLabel* ui::makeErrorLabel(QWidget* parent)
{
	auto* l = makeLabel(QString(), "Error", parent);
	l->setWordWrap(true);
	l->hide();
	return l;
}

QPushButton* ui::makeButton(const char* key, const char* objectName, QWidget* parent)
{
	auto* b = new QPushButton(Lang::getText(key), parent);
	b->setObjectName(QLatin1String(objectName));
	b->setAutoDefault(false);
	return b;
}

QWidget* ui::makeSeparator(QWidget* parent)
{
	auto* sep = new QFrame(parent);
	sep->setObjectName(QStringLiteral("Separator"));
	sep->setFrameShape(QFrame::HLine);
	return sep;
}

void ui::setError(QLabel* label, const QString& text)
{
	label->setText(text);
	label->setVisible(!text.isEmpty());
}

void ui::setStyleName(QWidget* widget, const char* objectName)
{
	widget->setObjectName(QLatin1String(objectName));
	widget->style()->unpolish(widget);
	widget->style()->polish(widget);
}
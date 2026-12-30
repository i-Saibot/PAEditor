#include "ui/dialogs/dialog.h"
#include "constants.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QListWidget>
#include <QScreen>
#include <QShowEvent>

namespace
{

QLabel* messageText(const QString& text, QWidget* parent)
{
	auto* label = new QLabel(text, parent);
	label->setObjectName(QStringLiteral("DialogText"));
	label->setWordWrap(true);
	label->setTextInteractionFlags(Qt::TextSelectableByMouse);
	label->setMinimumWidth(320);
	label->setMaximumWidth(460);
	return label;
}

bool showMessage(
	QWidget* parent,
	const QString& title,
	const QString& text,
	bool error,
	const QString& button1,
	const QString& button2 = {})
{
	ui::Dialog dlg(title, parent);
	QLabel* label = messageText(text, &dlg);

	if (error)
	{
		label->setObjectName(QStringLiteral("DialogError"));
	}
	dlg.content()->addWidget(label);
	dlg.addButton(button1, ui::Dialog::Button::Accept);

	if (!button2.isEmpty())
	{
		dlg.addButton(button2, ui::Dialog::Button::Reject);
	}
	dlg.layout()->setSizeConstraint(QLayout::SetFixedSize);
	return dlg.exec() == QDialog::Accepted;
}

}

ui::Dialog::Dialog(const QString& title, QWidget* parent) : QDialog(parent)
{
	setObjectName(QStringLiteral("Dialog"));
	setWindowTitle(title);

	setWindowFlags(
		Qt::Dialog
		| Qt::WindowTitleHint
		| Qt::WindowSystemMenuHint
		| Qt::WindowCloseButtonHint
	);
	auto* v = new QVBoxLayout(this);
	v->setContentsMargins(16, 16, 16, 14);
	v->setSpacing(14);

	m_content = new QVBoxLayout;
	m_content->setSpacing(8);
	v->addLayout(m_content, 1);

	auto* buttons = new QHBoxLayout;
	buttons->setSpacing(8);

	m_left = new QHBoxLayout;
	m_left->setSpacing(8);

	m_right = new QHBoxLayout;
	m_right->setSpacing(8);

	buttons->addLayout(m_left);
	buttons->addStretch();
	buttons->addLayout(m_right);

	v->addLayout(buttons);
}

QVBoxLayout* ui::Dialog::content() const
{
	return m_content;
}

QPushButton* ui::Dialog::addButton(const QString& text, Button kind)
{
	auto* b = new QPushButton(text, this);

	b->setAutoDefault(false);
	b->setMinimumWidth(80);

	switch (kind)
	{
		case Button::Accept:
		{
			b->setObjectName(QStringLiteral("Accent"));
			b->setDefault(true);
			connect(b, &QPushButton::clicked, this, &QDialog::accept);
			m_right->addWidget(b);
			break;
		}
		case Button::Reject:
		{
			connect(b, &QPushButton::clicked, this, &QDialog::reject);
			m_right->addWidget(b);
			break;
		}
		case Button::Danger:
		{
			b->setObjectName(QStringLiteral("Danger"));
			m_left->addWidget(b);
			break;
		}
		case Button::Normal:
		{
			m_right->addWidget(b);
			break;
		}
	}
	return b;
}

void ui::Dialog::showEvent(QShowEvent* event)
{
	QDialog::showEvent(event);

	const QWidget* owner = parentWidget() ? parentWidget()->window() : nullptr;
	const QRect area = (owner && owner->isVisible()) ? owner->frameGeometry() : screen()->availableGeometry();

	move(area.center() - rect().center());
}

void ui::info(
	QWidget* parent,
	const QString& title,
	const QString& text,
	const QString& button1,
	const QString& button2)
{
	showMessage(parent, title, text, false, button1, button2);
}

void ui::error(
	QWidget* parent,
	const QString& title,
	const QString& text,
	const QString& button1,
	const QString& button2)
{
	showMessage(parent, title, text, true, button1, button2);
}

bool ui::ask(
	QWidget* parent,
	const QString& title,
	const QString& text,
	const QString& yes,
	const QString& no)
{
	Dialog dlg(title, parent);

	dlg.content()->addWidget(messageText(text, &dlg));
	dlg.addButton(yes, Dialog::Button::Accept);
	dlg.addButton(no, Dialog::Button::Reject);
	dlg.layout()->setSizeConstraint(QLayout::SetFixedSize);

	return dlg.exec() == QDialog::Accepted;
}

int ui::list(
	QWidget* parent,
	const QString& title,
	const QStringList& items,
	const QString& button1,
	const QString& button2,
	int current)
{
	Dialog dlg(title, parent);

	auto* list = new QListWidget(&dlg);

	list->setObjectName(QStringLiteral("DialogList"));
	list->addItems(items);
	list->setCurrentRow(current);
	list->setMinimumWidth(240);

	dlg.content()->addWidget(list);
	dlg.addButton(button1, Dialog::Button::Accept);

	if (!button2.isEmpty())
	{
		dlg.addButton(button2, Dialog::Button::Reject);
	}
	QObject::connect(list, &QListWidget::itemDoubleClicked, &dlg, &QDialog::accept);

	if (dlg.exec() != QDialog::Accepted)
	{
		return constants::DIALOG_LIST_CLOSED;
	}
	return list->currentRow();
}
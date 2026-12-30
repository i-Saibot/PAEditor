#include "ui/topbar/languagebutton.h"
#include "ui/topbar/topbarwidgets.h"
#include "ui/icons.h"
#include "languages.h"

#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QToolButton>


ui::LanguageButton::LanguageButton(QWidget* parent) : QWidget(parent)
{
	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(0);

	QHBoxLayout* groupLayout = nullptr;
	QWidget* group = topbar_widgets::makeGroup(this, groupLayout);

	QToolButton* button = topbar_widgets::makeMenuButton(
		Icons::Kind::Globe,
		Lang::currentName(),
		group,
		&m_text
	);
	button->setToolTip(Lang::getText("LANGUAGE"));

	m_menu = new QMenu(button);

	for (const Lang::LanguageInfo& l : Lang::findLanguages())
	{
		QAction* a = m_menu->addAction(l.name, this, [this, file = l.file]
			{
				for (QAction* item : m_menu->actions())
				{
					item->setChecked(item->data().toString() == Lang::currentFile());
				}
				emit languageSelected(file);
			});
		a->setData(l.file);
		a->setCheckable(true);
		a->setChecked(l.file == Lang::currentFile());
	}
	connect(button, &QToolButton::clicked, this, [this, button]
		{
			m_menu->popup(button->mapToGlobal(QPoint(0, button->height())));
		});
	groupLayout->addWidget(button);
	root->addWidget(group);
}

void ui::LanguageButton::setCurrent(const QString& name, const QString& file)
{
	m_text->setText(name);

	for (QAction* a : m_menu->actions())
	{
		a->setChecked(a->data().toString() == file);
	}
}
#include "ui/topbar/updatebutton.h"
#include "ui/topbar/topbarwidgets.h"
#include "languages.h"

#include <QHBoxLayout>
#include <QStyle>
#include <QToolButton>


ui::UpdateButton::UpdateButton(QWidget* parent) : QWidget(parent)
{
	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(0);

	QHBoxLayout* groupLayout = nullptr;
	QWidget* group = topbar_widgets::makeGroup(this, groupLayout);

	m_button = topbar_widgets::makeGroupButton(QStringLiteral("-"), group);
	m_button->setProperty("version", true);
	m_button->setToolTip(Lang::getText("CHECK_UPDATES"));
	m_button->setCursor(Qt::PointingHandCursor);

	groupLayout->addWidget(m_button);
	root->addWidget(group);

	connect(m_button, &QToolButton::clicked, this, &UpdateButton::updateRequested);
}

void ui::UpdateButton::setVersion(const QString& version)
{
	m_button->setText(version);
}

void ui::UpdateButton::setUpdateAvailable(bool available)
{
	m_button->setProperty("updateAvailable", available);
	m_button->style()->unpolish(m_button);
	m_button->style()->polish(m_button);
}
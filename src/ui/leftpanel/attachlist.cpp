#include "ui/leftpanel/attachlist.h"
#include "ui/leftpanel/attachtree.h"
#include "attach/attachments.h"
#include "constants.h"
#include "languages.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{

QLabel* makeLabel(const QString& text, QAnyStringView objectName, QWidget* parent)
{
	auto* label = new QLabel(text, parent);
	label->setObjectName(objectName);
	return label;
}

}

ui::AttachList::AttachList(QWidget* parent) : QWidget(parent)
{
	setObjectName(QStringLiteral("AttachList"));
	setAttribute(Qt::WA_StyledBackground);

	auto* root = new QVBoxLayout(this);
	root->setContentsMargins(10, 10, 10, 10);
	root->setSpacing(8);

	auto* head = new QHBoxLayout;
	head->addWidget(makeLabel(Lang::getText("ATTACH_LIST"), "Title", this));
	head->addStretch();

	m_labelCount = makeLabel("0", "Muted", this);

	head->addWidget(m_labelCount);
	root->addLayout(head);

	m_tree = new AttachTree(this);
	root->addWidget(m_tree, 1);

	auto* info = makeLabel(Lang::getText("ATTACH_LIST_INFO"), "Muted", this);
	info->setWordWrap(true);
	info->ensurePolished();
	root->addWidget(info);

	m_deleteAll = new QPushButton(Lang::getText("ATTACH_LIST_DELETE_ALL"), this);
	m_deleteAll->setObjectName(QStringLiteral("AttachListDeleteAll"));
	root->addWidget(m_deleteAll);

	connect(m_tree, &AttachTree::noteRequested, this, &AttachList::noteRequested);
	connect(m_tree, &AttachTree::duplicateRequested, this, &AttachList::duplicateRequested);
	connect(m_tree, &AttachTree::symmetryRequested, this, &AttachList::symmetryRequested);
	connect(m_tree, &AttachTree::deleteRequested, this, &AttachList::deleteRequested);
	connect(m_tree, &AttachTree::addRequested, this, &AttachList::addRequested);
	connect(m_tree, &AttachTree::slotsSelectionChanged, this, &AttachList::selectionChanged);
	connect(m_deleteAll, &QPushButton::clicked, this, &AttachList::deleteAllRequested);
}

QList<int> ui::AttachList::selection() const
{
	return m_tree->selectedSlots();
}

void ui::AttachList::setProject(
	const AttachProject& project,
	int current,
	const QList<int>& selection,
	const std::function<QString(int)>& modelName)
{
	m_tree->setProject(project, current, selection, modelName);
	m_labelCount->setText(QStringLiteral("%1 / %2").arg(project.usedCount()).arg(constants::MAX_ATTACH_SLOTS));
}
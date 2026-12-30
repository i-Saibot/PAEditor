#include "ui/leftpanel/attachtree.h"
#include "attach/attachments.h"
#include "languages.h"

#include <QHeaderView>
#include <QKeyEvent>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>

namespace
{

enum ColumnAttribute
{
	Index,
	Bone,
	Object,
	Comment,

	Count
};

void setupHeader(QTreeWidget* tree)
{
	tree->setColumnCount(Count);
	tree->setHeaderLabels(
		{
			QStringLiteral("#"),
			Lang::getText("BONE"),
			Lang::getText("OBJECT"),
			Lang::getText("COMMENT")
		});
	auto* header = tree->header();
	header->setSectionsMovable(false);
	header->setMinimumSectionSize(24);
	header->setTextElideMode(Qt::ElideRight);
	header->setDefaultAlignment(Qt::AlignCenter);
	header->setSectionResizeMode(Index, QHeaderView::Fixed);
	header->setSectionResizeMode(Bone, QHeaderView::Interactive);
	header->setSectionResizeMode(Object, QHeaderView::Interactive);
	header->setSectionResizeMode(Comment, QHeaderView::Stretch);

	tree->setColumnWidth(Index, 28);
	tree->setColumnWidth(Bone, 100);
	tree->setColumnWidth(Object, 58);

	for (int i = 0; i < Count; ++i)
	{
		tree->headerItem()->setTextAlignment(i, Qt::AlignCenter);
	}
}

}

ui::AttachTree::AttachTree(QWidget* parent) : QTreeWidget(parent)
{
	setObjectName(QStringLiteral("AttachListTree"));
	setRootIsDecorated(false);
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setAlternatingRowColors(true);
	setMouseTracking(true);
	setUniformRowHeights(true);
	setTextElideMode(Qt::ElideRight);
	setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	setContextMenuPolicy(Qt::CustomContextMenu);
	setupHeader(this);

	m_addAttach = new QPushButton(Lang::getText("ADD_ATTACH"), viewport());
	m_addAttach->setObjectName(QStringLiteral("AttachListAddAttach"));
	m_addAttach->setCursor(Qt::PointingHandCursor);
	m_addAttach->setFocusPolicy(Qt::NoFocus);

	viewport()->installEventFilter(this);

	setupConnections();
}

QList<int> ui::AttachTree::selectedSlots() const
{
	QList<int> out;

	for (QTreeWidgetItem* item : selectedItems())
	{
		out.append(item->data(0, Qt::UserRole).toInt());
	}
	std::sort(out.begin(), out.end());
	return out;
}

void ui::AttachTree::setProject(
	const AttachProject& project,
	int current,
	const QList<int>& selection,
	const std::function<QString(int)>& modelName)
{
	const QSignalBlocker block(this);

	QList<int> used;

	for (int i = 0; i < constants::MAX_ATTACH_SLOTS; ++i)
	{
		if (project.items[size_t(i)].used)
		{
			used << i;
		}
	}
	bool sameRows = topLevelItemCount() == used.size();

	for (int r = 0; sameRows && r < used.size(); ++r)
	{
		sameRows = topLevelItem(r)->data(0, Qt::UserRole).toInt() == used[r];
	}
	if (!sameRows)
	{
		clear();

		for (int i : std::as_const(used))
		{
			auto* item = new QTreeWidgetItem(this);
			item->setData(0, Qt::UserRole, i);
			item->setText(0, QString::number(i));
			item->setTextAlignment(0, Qt::AlignCenter);
			item->setTextAlignment(2, Qt::AlignCenter);
		}
	}
	QTreeWidgetItem* currentRow = nullptr;

	for (int r = 0; r < used.size(); ++r)
	{
		QTreeWidgetItem* item = topLevelItem(r);
		const int i = used[r];
		const AttachSlot& s = project.items[size_t(i)];

		item->setText(Bone, samp_bones::name(s.bone));

		if (!s.hasModel())
		{
			item->setText(Object, QStringLiteral("—"));
			item->setForeground(Object, QColor(0x8C, 0x8C, 0x8C));
			item->setToolTip(Object, QString());
		}
		else
		{
			item->setText(Object, QString::number(s.model));
			item->setData(Object, Qt::ForegroundRole, QVariant());
			item->setToolTip(Object, modelName ? modelName(s.model) : QString());
		}
		item->setText(Comment, s.note);

		if (item->isSelected() != selection.contains(i))
		{
			item->setSelected(selection.contains(i));
		}
		if (i == current)
		{
			currentRow = item;
		}
	}
	if (currentItem() != currentRow)
	{
		setCurrentItem(currentRow, 0, QItemSelectionModel::NoUpdate);
	}
	viewport()->update();
	m_addAttach->setVisible(project.usedCount() < constants::MAX_ATTACH_SLOTS);

	placeAddButton();
	QMetaObject::invokeMethod(this, [this] { placeAddButton(); }, Qt::QueuedConnection);
}

bool ui::AttachTree::eventFilter(QObject* watched, QEvent* event)
{
	if (watched == viewport() && (event->type() == QEvent::Resize || event->type() == QEvent::Show))
	{
		placeAddButton();
	}
	return QTreeWidget::eventFilter(watched, event);
}

void ui::AttachTree::keyPressEvent(QKeyEvent* event)
{
	if (event->key() == Qt::Key_Delete)
	{
		emit deleteRequested();
		return;
	}
	QTreeWidget::keyPressEvent(event);
}

void ui::AttachTree::setupConnections()
{
	connect(this, &QTreeWidget::customContextMenuRequested, this, &AttachTree::showContextMenu);
	connect(m_addAttach, &QPushButton::clicked, this, &AttachTree::addRequested);

	connect(this, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem*, int column)
		{
			if (column == Comment)
			{
				emit noteRequested();
			}
		});
	connect(this, &QTreeWidget::itemSelectionChanged, this, [this]
		{
			QTreeWidgetItem* item = currentItem();
			const int currentId = (item && item->isSelected()) ? item->data(0, Qt::UserRole).toInt() : -1;

			emit slotsSelectionChanged(selectedSlots(), currentId);
		});
}

void ui::AttachTree::showContextMenu(const QPoint& pos)
{
	QTreeWidgetItem* item = itemAt(pos);

	if (!item)
	{
		return;
	}
	if (!item->isSelected())
	{
		clearSelection();
		setCurrentItem(item);
	}
	const bool hasNote = !item->text(Comment).isEmpty();

	QMenu menu(this);

	menu.addAction(
		hasNote ? Lang::getText("EDIT_COMMENT_MENU") : Lang::getText("ADD_COMMENT_MENU"),
		this,
		&AttachTree::noteRequested
	);
	menu.addSeparator();

	menu.addAction(Lang::getText("DUPLICATE_MENU"), this, &AttachTree::duplicateRequested);
	menu.addAction(Lang::getText("SYMMETRY_MENU"), this, &AttachTree::symmetryRequested);

	menu.addSeparator();

	menu.addAction(Lang::getText("DELETE"), QKeySequence::Delete, this, &AttachTree::deleteRequested);
	menu.exec(viewport()->mapToGlobal(pos));
}

void ui::AttachTree::placeAddButton()
{
	const int rows = topLevelItemCount();
	int y = 4;

	if (rows > 0)
	{
		const QRect last = visualItemRect(topLevelItem(rows - 1));
		y = last.bottom() + 5;
	}
	m_addAttach->setGeometry(4, y, viewport()->width() - 8, 28);
}
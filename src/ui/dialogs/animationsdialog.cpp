#include "ui/dialogs/animationsdialog.h"
#include "ui/dialogs/dialogutils.h"
#include "ui/lineedit.h"
#include "languages.h"
#include "storage/paestorage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>


ui::AnimationsDialog::AnimationsDialog(PaeStorage* storage, int current, QWidget* parent)
	: Dialog(Lang::getText("ANIMATIONS"), parent), m_storage(storage)
{
	setMinimumSize(720, 520);

	auto* columns = new QHBoxLayout;
	columns->setSpacing(10);
	columns->addLayout(makeFavoritesColumn(), 1);
	columns->addLayout(makeAllColumn(), 1);
	content()->addLayout(columns, 1);

	fillAll(current);
	reloadFavorites();

	if (m_all->currentItem())
	{
		m_all->scrollToItem(m_all->currentItem(), QAbstractItemView::PositionAtCenter);
	}
	m_search->setFocus();
}

int ui::AnimationsDialog::animation() const
{
	return m_result;
}

QVBoxLayout* ui::AnimationsDialog::makeFavoritesColumn()
{
	auto* root = new QVBoxLayout;
	root->setSpacing(8);
	root->addWidget(makeLabel(Lang::getText("MY_LIST"), "Section", this));

	m_favorites = new QListWidget(this);
	root->addWidget(m_favorites, 1);

	auto* row = new QHBoxLayout;
	auto* remove = makeButton("REMOVE_FROM_LIST", "Danger", this);
	row->addWidget(remove);
	row->addStretch();

	auto* apply = makeButton("APPLY", "Accent", this);
	row->addWidget(apply);
	root->addLayout(row);

	connect(remove, &QPushButton::clicked, this, &AnimationsDialog::removeFavorite);
	connect(apply, &QPushButton::clicked, this, [this] { choose(m_favorites->currentItem()); });
	connect(m_favorites, &QListWidget::itemDoubleClicked, this, &AnimationsDialog::choose);
	return root;
}

QVBoxLayout* ui::AnimationsDialog::makeAllColumn()
{
	auto* root = new QVBoxLayout;
	root->setSpacing(8);
	root->addWidget(makeLabel(Lang::getText("ALL_SAMP_ANIMATIONS"), "Section", this));

	m_search = new LineEdit(this);
	m_search->setPlaceholderText(Lang::getText("ANIM_SEARCH_PLACEHOLDER"));
	m_search->setClearButtonEnabled(true);
	root->addWidget(m_search);

	m_all = new QListWidget(this);
	m_all->setUniformItemSizes(true);
	root->addWidget(m_all, 1);

	auto* row = new QHBoxLayout;
	row->setSpacing(8);

	m_favName = new LineEdit(this);
	m_favName->setPlaceholderText(Lang::getText("LIST_NAME_PLACEHOLDER"));
	row->addWidget(m_favName, 1);

	auto* add = makeButton("ADD_TO_LIST", "", this);
	row->addWidget(add);

	auto* apply = makeButton("APPLY", "Accent", this);
	row->addWidget(apply);
	root->addLayout(row);

	m_error = makeErrorLabel(this);
	root->addWidget(m_error);

	connect(m_search, &QLineEdit::textChanged, this, &AnimationsDialog::filterAll);
	connect(add, &QPushButton::clicked, this, &AnimationsDialog::addFavorite);
	connect(m_favName, &QLineEdit::returnPressed, this, &AnimationsDialog::addFavorite);
	connect(apply, &QPushButton::clicked, this, [this] { choose(m_all->currentItem()); });
	connect(m_all, &QListWidget::itemDoubleClicked, this, &AnimationsDialog::choose);
	return root;
}

void ui::AnimationsDialog::fillAll(int current)
{
	for (int i = 1; i < samp_animations::count(); ++i)
	{
		auto* item = new QListWidgetItem(
			QStringLiteral("%1 - %2")
			.arg(i)
			.arg(samp_animations::fullName(i)),
			m_all
		);
		item->setData(Qt::UserRole, i);

		if (i == current)
		{
			m_all->setCurrentItem(item);
		}
	}
}

void ui::AnimationsDialog::choose(const QListWidgetItem* item)
{
	if (!item)
	{
		return;
	}
	m_result = item->data(Qt::UserRole).toInt();
	accept();
}

void ui::AnimationsDialog::reloadFavorites()
{
	m_favorites->clear();

	for (const FavoriteAnimation& a : m_storage->animations())
	{
		auto* item = new QListWidgetItem(
			QStringLiteral("%1   -   %2 (%3)")
			.arg(a.name, samp_animations::fullName(a.index))
			.arg(a.index), m_favorites
		);
		item->setData(Qt::UserRole, a.index);
	}
}

void ui::AnimationsDialog::filterAll(const QString& text)
{
	const QString filter = text.trimmed();

	for (int i = 0; i < m_all->count(); ++i)
	{
		auto* item = m_all->item(i);
		item->setHidden(!item->text().contains(filter, Qt::CaseInsensitive));
	}
}

void ui::AnimationsDialog::addFavorite()
{
	const auto* item = m_all->currentItem();

	if (!item)
	{
		setError(m_error, Lang::getText("SELECT_ANIMATION"));
		return;
	}
	const int index = item->data(Qt::UserRole).toInt();
	auto list = m_storage->animations();

	for (const FavoriteAnimation& a : list)
	{
		if (a.index == index)
		{
			setError(m_error, Lang::getText("ANIMATION_EXISTS"));
			return;
		}
	}
	QString name = m_favName->text().trimmed();

	if (name.isEmpty())
	{
		QString lib;
		samp_animations::split(index, lib, name);
	}
	list.append({ name, index });
	m_storage->setAnimations(list);
	m_favName->clear();
	setError(m_error, QString());
	reloadFavorites();
}

void ui::AnimationsDialog::removeFavorite()
{
	const int row = m_favorites->currentRow();
	auto list = m_storage->animations();

	if (row < 0 || row >= list.size())
	{
		return;
	}
	list.removeAt(row);
	m_storage->setAnimations(list);
	reloadFavorites();
}
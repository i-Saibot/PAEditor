#include "ui/modelgrid/modelgrid.h"
#include "ui/modelgrid/modelgridconstants.h"
#include "ui/modelgrid/modelgriddelegate.h"
#include "ui/modelgrid/modelgridmodel.h"
#include "ui/lineedit.h"
#include "languages.h"

#include <QEvent>
#include <QLabel>
#include <QListView>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>


ui::ModelGrid::ModelGrid(PreviewRenderer* previews, PreviewRenderer::Kind kind, QWidget* parent)
	: QWidget(parent), m_kind(kind)
{
	auto* root = new QVBoxLayout(this);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(8);

	m_search = new LineEdit(this);
	m_search->setPlaceholderText(Lang::getText("SEARCH_ID_OR_MODEL"));
	m_search->setClearButtonEnabled(true);
	root->addWidget(m_search);

	makeView(previews);
	root->addWidget(m_view, 1);

	m_empty = new QLabel(Lang::getText("GRID_EMPTY"), this);
	m_empty->setObjectName(QStringLiteral("Muted"));
	m_empty->setAlignment(Qt::AlignCenter);
	m_empty->hide();
	root->addWidget(m_empty, 1);

	m_scrollTimer = new QTimer(this);
	m_scrollTimer->setSingleShot(true);
	m_scrollTimer->setInterval(modelgrid::SCROLL_SETTLE_MS);

	connect(m_scrollTimer, &QTimer::timeout, this, [this]
		{
			m_delegate->scrolling = false;
			m_view->viewport()->update();
		});
	connect(m_view->verticalScrollBar(), &QScrollBar::valueChanged, this, [this]
		{
			m_delegate->scrolling = true;
			m_scrollTimer->start();
		});
	connect(previews, &PreviewRenderer::ready, this, [this](int kind, int)
		{
			if (kind == m_kind)
			{
				m_view->viewport()->update();
			}
		});
	connect(previews, &PreviewRenderer::cleared, this, [this]
		{
			m_delegate->clearPixmaps();
			m_view->viewport()->update();
		});
	connect(m_search, &QLineEdit::textChanged, this, [this](const QString& text)
		{
			const int current = currentId();
			m_model->setFilter(text);
			setCurrentId(current);
			updateEmpty();
		});
	connect(m_view, &QListView::clicked, this, [this](const QModelIndex& index)
		{
			emit idClicked(m_model->idAt(index.row()));
		});
	connect(m_view, &QListView::activated, this, [this](const QModelIndex& index)
		{
			emit idActivated(m_model->idAt(index.row()));
		});
}

void ui::ModelGrid::setIds(const QList<int>& ids)
{
	const int current = currentId();
	m_ids = ids;
	m_model->setIds(ids);
	setCurrentId(current);
	updateEmpty();
}

int ui::ModelGrid::count() const
{
	return m_ids.size();
}

bool ui::ModelGrid::contains(int id) const
{
	return m_ids.contains(id);
}

int ui::ModelGrid::currentId() const
{
	const QModelIndex index = m_view->currentIndex();
	return index.isValid() && m_view->selectionModel()->isSelected(index) ? m_model->idAt(index.row()) : -1;
}

void ui::ModelGrid::setCurrentId(int id)
{
	const int row = m_model->rowOf(id);

	if (row < 0)
	{
		m_view->clearSelection();
		return;
	}
	const QModelIndex index = m_model->index(row);
	m_view->setCurrentIndex(index);
	m_view->scrollTo(index, QAbstractItemView::PositionAtCenter);
}

bool ui::ModelGrid::eventFilter(QObject* watched, QEvent* event)
{
	if (watched == m_view->viewport() && event->type() == QEvent::Resize)
	{
		updateTileSize();
	}
	return QWidget::eventFilter(watched, event);
}

void ui::ModelGrid::makeView(PreviewRenderer* previews)
{
	m_model = new ModelGridModel(previews, m_kind, this);
	m_view = new QListView(this);
	m_view->setObjectName(QStringLiteral("ModelGrid"));
	m_view->setModel(m_model);

	m_delegate = new TileDelegate(previews, m_kind, m_view);
	m_view->setItemDelegate(m_delegate);
	m_view->setViewMode(QListView::IconMode);
	m_view->setResizeMode(QListView::Adjust);
	m_view->setMovement(QListView::Static);
	m_view->setUniformItemSizes(true);
	m_view->setSelectionMode(QAbstractItemView::SingleSelection);
	m_view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
	m_view->setMouseTracking(true);
	m_view->setWordWrap(false);
	m_view->setSpacing(0);
	m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
	m_view->viewport()->installEventFilter(this);
}

void ui::ModelGrid::updateEmpty()
{
	const bool empty = m_model->rowCount() == 0;
	m_view->setVisible(!empty);
	m_empty->setVisible(empty);
}

void ui::ModelGrid::updateTileSize()
{
	const int width = m_view->viewport()->width() - 1;
	const int columns = qMax(1, width / modelgrid::MIN_TILE_WIDTH);
	const int tileWidth = qMax(modelgrid::MIN_TILE_WIDTH, width / columns);
	const QSize size(tileWidth, qMin(tileWidth, modelgrid::MIN_TILE_WIDTH + 40) + modelgrid::TEXT_HEIGHT);

	if (size == m_delegate->tileSize)
	{
		return;
	}
	m_delegate->tileSize = size;
	m_view->setGridSize(size);
}
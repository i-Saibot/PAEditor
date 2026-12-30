#include "ui/skinselector.h"
#include "ui/icons.h"
#include "languages.h"
#include "constants.h"

#include <QHBoxLayout>
#include <QToolButton>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>
#include <QSignalBlocker>


namespace
{

QToolButton* makeButtonNav(QWidget* owner, ui::Icons::Kind kind)
{
	auto* b = new QToolButton(owner);
	b->setObjectName(QStringLiteral("SkinSelectorNav"));
	b->setIcon(ui::Icons::make(kind, QColor(0xE6, 0xE6, 0xE6), 16));
	b->setIconSize(QSize(16, 16));
	b->setFixedSize(28, 28);
	b->setToolTip(Lang::getText("SKIN_TOOLTIP"));
	b->setContextMenuPolicy(Qt::CustomContextMenu);
	b->setFocusPolicy(Qt::NoFocus);
	return b;
}

}

ui::SkinSelector::SkinSelector(QWidget* parent) : QWidget(parent)
{
	setObjectName(QStringLiteral("SkinSelector"));
	setAttribute(Qt::WA_StyledBackground);

	auto* root = new QHBoxLayout(this);
	root->setContentsMargins(10, 1, 1, 1);
	root->setSpacing(8);

	auto* caption = new QLabel(Lang::getText("SKIN"), this);
	caption->setObjectName(QStringLiteral("SkinSelectorCaption"));
	root->addWidget(caption);

	auto* prev = makeButtonNav(this, Icons::Kind::NavLeft);
	root->addWidget(prev);

	m_skinSpin = new QSpinBox(this);
	m_skinSpin->setObjectName(QStringLiteral("SkinSelectorSpin"));
	m_skinSpin->setRange(constants::MIN_ID_SKIN, constants::MAX_ID_SKIN);
	m_skinSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
	m_skinSpin->setKeyboardTracking(false);
	m_skinSpin->setFixedWidth(52);
	m_skinSpin->setAlignment(Qt::AlignCenter);
	root->addWidget(m_skinSpin);

	auto* next = makeButtonNav(this, Icons::Kind::NavRight);
	root->addWidget(next);

	auto* list = new QPushButton(Lang::getText("SKIN_LIST"), this);
	list->setObjectName(QStringLiteral("SkinSelectorList"));
	list->setIcon(Icons::make(Icons::Kind::List, QColor(0xA8, 0xA8, 0xA8), 14));
	list->setIconSize(QSize(14, 14));
	list->setCursor(Qt::PointingHandCursor);
	list->setFocusPolicy(Qt::NoFocus);
	list->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	root->addWidget(list);

	connect(list, &QPushButton::clicked, this, &SkinSelector::chooseSkinRequested);
	connect(prev, &QToolButton::clicked, this, [this] { emit stepSkinRequested(-1, false); });
	connect(next, &QToolButton::clicked, this, [this] { emit stepSkinRequested(1, false); });
	connect(prev, &QToolButton::customContextMenuRequested, this, [this] { emit stepSkinRequested(-1, true); });
	connect(next, &QToolButton::customContextMenuRequested, this, [this] { emit stepSkinRequested(1, true); });

	connect(m_skinSpin, &QSpinBox::valueChanged, this, [this](int id) { emit applySkinRequested(id, true); });
	//connect(m_skinSpin, &QSpinBox::editingFinished, m_skinSpin, &QWidget::clearFocus);
}

void ui::SkinSelector::setSkin(int id)
{
	const QSignalBlocker blocker(m_skinSpin);
	m_skinSpin->setValue(id);
}
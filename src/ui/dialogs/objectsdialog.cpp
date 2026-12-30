#include "ui/dialogs/objectsdialog.h"
#include "ui/dialogs/dialogutils.h"
#include "ui/modelgrid/modelgrid.h"
#include "storage/paestorage.h"
#include "ui/lineedit.h"

#include "languages.h"
#include "constants.h"
#include "gamedata.h"

#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>


namespace
{

QFrame* makeCard(const char* titleKey, QWidget* parent)
{
	auto* card = new QFrame(parent);
	card->setObjectName(QStringLiteral("Card"));

	auto* v = new QVBoxLayout(card);
	v->setContentsMargins(12, 10, 12, 12);
	v->setSpacing(6);
	v->addWidget(ui::makeLabel(Lang::getText(titleKey), "Section", card));
	return card;
}

}

ui::ObjectsDialog::ObjectsDialog(PaeStorage* storage, PreviewRenderer* previews, int current, QWidget* parent)
	: Dialog(Lang::getText("OBJECTS"), parent), m_storage(storage), m_previews(previews)
{
	setMinimumSize(680, 700);
	setWindowFlag(Qt::WindowMaximizeButtonHint);

	m_tabs = new QTabWidget(this);
	m_tabs->setObjectName(QStringLiteral("DialogProjectTabs"));

	auto* specifyPage = makeSpecifyPage(current);

	m_saved = new ModelGrid(previews, PreviewRenderer::Object, m_tabs);
	m_custom = new ModelGrid(previews, PreviewRenderer::Object, m_tabs);
	m_standard = new ModelGrid(previews, PreviewRenderer::Object, m_tabs);

	m_tabs->addTab(specifyPage, Lang::getText("TAB_SPECIFY"));
	m_tabs->addTab(m_saved, Lang::getText("TAB_SAVED"));
	m_tabs->addTab(m_standard, Lang::getText("TAB_STANDARD"));
	m_tabs->addTab(m_custom, Lang::getText("TAB_MODELS"));
	m_tabs->tabBar()->setDrawBase(false);
	m_tabs->tabBar()->setExpanding(true);
	m_tabs->tabBar()->setDocumentMode(true);
	content()->addWidget(m_tabs, 1);

	m_error = makeLabel(QString(), "Error", this);
	m_error->setWordWrap(true);
	m_error->hide();
	content()->addWidget(m_error);

	auto* sep = new QFrame(this);
	sep->setObjectName(QStringLiteral("Separator"));
	sep->setFrameShape(QFrame::HLine);
	content()->addWidget(sep);

	auto* row = new QHBoxLayout;
	row->setSpacing(8);

	m_remove = makeButton("REMOVE_FROM_LIST", "Danger", this);
	row->addWidget(m_remove);

	m_addSelected = makeButton("ADD_TO_LIST", "", this);
	row->addWidget(m_addSelected);
	row->addStretch();

	m_setSelected = makeButton("SET", "Accent", this);
	row->addWidget(m_setSelected);
	content()->addLayout(row);

	addButton(Lang::getText("CLOSE"), Button::Reject);

	connect(m_remove, &QPushButton::clicked, this, &ObjectsDialog::removeCurrent);

	connect(m_addSelected, &QPushButton::clicked, this, [this]
		{
			if (const auto* grid = currentGrid(); grid && grid->currentId() != -1)
			{
				addModel(grid->currentId());
			}
		});
	connect(m_setSelected, &QPushButton::clicked, this, [this]
		{
			if (const auto* grid = currentGrid(); grid && grid->currentId() != -1)
			{
				choose(grid->currentId());
			}
		});
	connect(m_tabs, &QTabWidget::currentChanged, this, [this]
		{
			updateButtons();
			showError(QString());
		});
	for (ModelGrid* grid : { m_saved, m_custom, m_standard })
	{
		connect(grid, &ModelGrid::idClicked, this, [this](int id)
			{
				m_input->setText(QString::number(id));
				showError(QString());
			});
		connect(grid, &ModelGrid::idActivated, this, [this](int id) { choose(id); });
	}
	auto* data = previews->data();
	m_custom->setIds(data->customObjectIds());

	auto standard = data->standardObjectIds();
	standard.removeAll(1);
	m_standard->setIds(standard);

	reload();

	for (ModelGrid* grid : { m_saved, m_standard, m_custom })
	{
		if (grid->contains(current))
		{
			m_tabs->setCurrentWidget(grid);
			grid->setCurrentId(current);
			break;
		}
	}
	updateButtons();

	if (m_tabs->currentWidget() == specifyPage)
	{
		m_input->setFocus();
	}
}

ui::ObjectsDialog::~ObjectsDialog()
{
	m_previews->cancelPending();
}

int ui::ObjectsDialog::model() const
{
	return m_result;
}

bool ui::ObjectsDialog::manualRequested() const
{
	return m_manual;
}

AttachSlot ui::ObjectsDialog::manualSlot() const
{
	return m_manualSlot;
}

QWidget* ui::ObjectsDialog::makeSpecifyPage(int current)
{
	auto* page = new QWidget(this);
	auto* v = new QVBoxLayout(page);
	v->setContentsMargins(0, 0, 0, 0);
	v->setSpacing(8);
	v->addWidget(makeModelCard(page, current));
	v->addWidget(makeManualCard(page));
	v->addStretch();
	return page;
}

QWidget* ui::ObjectsDialog::makeModelCard(QWidget* parent, int current)
{
	auto* card = makeCard("OBJECT_MODEL", parent);
	auto* v = static_cast<QVBoxLayout*>(card->layout());

	auto* row = new QHBoxLayout;
	row->setSpacing(8);

	m_input = new LineEdit(card);
	m_input->setValidator(new QIntValidator(constants::MIN_CUSTOM_MODEL, constants::MAX_OBJECT_MODEL, m_input));

	m_input->setPlaceholderText(
		QStringLiteral("%1…%2, %3…%4")
		.arg(constants::MIN_OBJECT_MODEL).arg(constants::MAX_OBJECT_MODEL)
		.arg(constants::MAX_CUSTOM_MODEL).arg(constants::MIN_CUSTOM_MODEL));

	if (isValidObjectModel(current))
	{
		m_input->setText(QString::number(current));
	}
	row->addWidget(m_input, 1);

	auto* set = makeButton("SET", "Accent", card);
	row->addWidget(set);

	auto* add = makeButton("ADD_TO_LIST", "", card);
	row->addWidget(add);
	v->addLayout(row);

	auto* link = makeLabel(
		QString(constants::MODEL_SEARCH_LINK)
		.arg(Lang::getText("SEARCH_MODEL_IDS")),
		"Muted",
		card
	);
	link->setOpenExternalLinks(true);
	v->addWidget(link);

	const auto request = [this] { choose(inputModel()); };

	connect(set, &QPushButton::clicked, this, request);
	connect(m_input, &QLineEdit::returnPressed, this, request);
	connect(add, &QPushButton::clicked, this, [this] { addModel(inputModel()); });
	return card;
}

QWidget* ui::ObjectsDialog::makeManualCard(QWidget* parent)
{
	auto* card = makeCard("MANUAL_INPUT_TITLE", parent);
	auto* v = static_cast<QVBoxLayout*>(card->layout());

	auto* hint = makeLabel(Lang::getText("MANUAL_INPUT_HINT"), "Muted", card);
	hint->setWordWrap(true);
	v->addWidget(hint);

	m_manualText = new PlainTextEdit(card);
	m_manualText->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
	m_manualText->setPlaceholderText(QString(constants::EXAMPLE_FOR_INPUT));
	m_manualText->setFixedHeight(90);

	v->addWidget(m_manualText);
	v->addWidget(makeLabel(Lang::getText("COMMENT"), "Muted", card));

	m_manualNote = new LineEdit(card);
	m_manualNote->setMaxLength(constants::MAX_NOTE_LENGTH);
	v->addWidget(m_manualNote);

	auto* row = new QHBoxLayout;
	row->setSpacing(8);

	m_manualStatus = makeLabel(QString(), "Muted", card);
	m_manualStatus->setWordWrap(true);
	row->addWidget(m_manualStatus, 1);

	auto* create = makeButton("CREATE", "Accent", card);
	row->addWidget(create, 0, Qt::AlignTop);
	v->addLayout(row);

	connect(m_manualText, &QPlainTextEdit::textChanged, this, [this] { validateManual(); });
	connect(create, &QPushButton::clicked, this, &ObjectsDialog::createManual);
	return card;
}

void ui::ObjectsDialog::reload()
{
	m_saved->setIds(m_storage->objects());
	showError(QString());
}

void ui::ObjectsDialog::choose(int model)
{
	if (!isValidObjectModel(model))
	{
		showError(Lang::getText("INVALID_OBJECT_MODEL"));
		return;
	}
	m_result = model;
	accept();
}

void ui::ObjectsDialog::addModel(int model)
{
	if (!isValidObjectModel(model))
	{
		showError(Lang::getText("INVALID_OBJECT_MODEL"));
		return;
	}
	auto list = m_storage->objects();

	if (list.contains(model))
	{
		showError(Lang::getText("OBJECT_MODEL_EXISTS"));
		return;
	}
	list.append(model);
	m_storage->setObjects(list);
	reload();
}

void ui::ObjectsDialog::removeCurrent()
{
	const int model = m_saved->currentId();

	if (model == constants::INVALID_MODEL_ID)
	{
		return;
	}
	auto list = m_storage->objects();
	list.removeAll(model);
	m_storage->setObjects(list);
	reload();
}

void ui::ObjectsDialog::createManual()
{
	if (!validateManual())
	{
		return;
	}
	m_manualSlot.note = m_manualNote->text().trimmed();
	m_manual = true;
	accept();
}

void ui::ObjectsDialog::updateButtons()
{
	const QWidget* page = m_tabs->currentWidget();
	m_remove->setVisible(page == m_saved);
	m_addSelected->setVisible(page == m_custom || page == m_standard);
	m_setSelected->setVisible(currentGrid() != nullptr);
}

void ui::ObjectsDialog::showError(const QString& text)
{
	m_error->setText(text);
	m_error->setVisible(!text.isEmpty());
}

ui::ModelGrid* ui::ObjectsDialog::currentGrid() const
{
	return qobject_cast<ModelGrid*>(m_tabs->currentWidget());
}

int ui::ObjectsDialog::inputModel() const
{
	bool ok = false;
	const int v = m_input->text().trimmed().toInt(&ok);
	return ok ? v : constants::INVALID_MODEL_ID;
}

bool ui::ObjectsDialog::validateManual()
{
	QString err;
	AttachSlot slot;
	bool valid = parseAttachInput(m_manualText->toPlainText(), slot, nullptr, &err);

	if (valid && !isValidObjectModel(slot.model))
	{
		valid = false;
		err = Lang::getText("INVALID_OBJECT_MODEL_SET");
	}
	if (valid)
	{
		m_manualSlot = slot;
		setStyleName(m_manualStatus, "Muted");
		m_manualStatus->setText(Lang::getText("OBJECT_BONE_INFO").arg(slot.model).arg(Lang::getBoneName(slot.bone)));
	}
	else
	{
		setStyleName(m_manualStatus, "Error");
		m_manualStatus->setText(m_manualText->toPlainText().trimmed().isEmpty() ? QString() : err);
	}
	return valid;
}
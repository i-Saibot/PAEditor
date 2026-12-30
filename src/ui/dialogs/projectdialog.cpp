#include "ui/dialogs/projectdialog.h"
#include "ui/lineedit.h"
#include "languages.h"
#include "constants.h"

#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>


namespace
{

QLabel* makeLabel(const QString& text, const char* objectName, QWidget* parent)
{
	auto* l = new QLabel(text, parent);
	l->setObjectName(QLatin1String(objectName));
	return l;
}

QPushButton* makeButton(const char* key, const char* objectName, QWidget* parent)
{
	auto* b = new QPushButton(Lang::getText(key), parent);
	b->setObjectName(QLatin1String(objectName));
	b->setAutoDefault(false);
	return b;
}

QWidget* makeItem(const ui::ProjectItem& project, QWidget* parent)
{
	auto* w = new QWidget(parent);
	w->setAttribute(Qt::WA_TransparentForMouseEvents);

	auto* v = new QVBoxLayout(w);
	v->setContentsMargins(10, 7, 10, 7);
	v->setSpacing(2);

	auto* title = makeLabel(project.name, project.exists ? "" : "Muted", w);
	QFont f = title->font();
	f.setBold(true);
	title->setFont(f);

	v->addWidget(title);
	v->addWidget(makeLabel(project.details, project.exists ? "Muted" : "Error", w));
	return w;
}

}

ui::ProjectDialog::ProjectDialog(Mode mode, QWidget* parent)
	: Dialog(Lang::getText(mode == Create ? "CREATE_PROJECT" : mode == Open ? "LOAD_PROJECT" : "PROJECTS_TITLE"),
	parent)
{
	setMinimumWidth(560);

	if (mode != Create)
	{
		setMinimumHeight(560);
	}
	auto* createPage = makeCreatePage(mode);
	auto* openPage = makeOpenPage();
	QTabWidget* tabs = nullptr;

	if (mode == Start)
	{
		tabs = new QTabWidget(this);
		tabs->setObjectName(QStringLiteral("DialogProjectTabs"));
		tabs->addTab(createPage, Lang::getText("CREATE"));
		tabs->addTab(openPage, Lang::getText("LOAD"));
		tabs->tabBar()->setDrawBase(false);
		tabs->tabBar()->setExpanding(true);
		tabs->tabBar()->setDocumentMode(true);
		content()->addWidget(tabs, 1);
	}
	else if (mode == Create)
	{
		content()->addWidget(createPage);
		openPage->hide();
	}
	else
	{
		content()->addWidget(openPage, 1);
		createPage->hide();
	}
	m_error = makeLabel(QString(), "Error", this);
	m_error->setWordWrap(true);
	m_error->hide();
	content()->addWidget(m_error);

	auto* sep = new QFrame(this);
	sep->setObjectName(QStringLiteral("Separator"));
	sep->setFrameShape(QFrame::HLine);
	content()->addWidget(sep);

	auto* rootRow = new QHBoxLayout;
	rootRow->setSpacing(8);
	rootRow->addWidget(makeLabel(Lang::getText("DATA_FOLDER") + QLatin1Char(':'), "Muted", this));

	m_rootLabel = makeLabel(QString(), "Muted", this);
	m_rootLabel->setToolTip(Lang::getText("DATA_FOLDER_HINT"));
	m_rootLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	rootRow->addWidget(m_rootLabel, 1);

	auto* change = makeButton("CHANGE", "", this);
	rootRow->addWidget(change);
	content()->addLayout(rootRow);

	addButton(Lang::getText("CLOSE"), Button::Reject);

	connect(change, &QPushButton::clicked, this, &ProjectDialog::rootRequested);

	if (tabs)
	{
		connect(tabs, &QTabWidget::currentChanged, this, [this](int index)
			{
				showError(QString());

				if (index == 0)
				{
					m_name->setFocus();
				}
				else
				{
					m_list->setFocus();
				}
			});
	}
	if (mode == Open)
	{
		m_list->setFocus();
	}
	else
	{
		m_name->setFocus();
	}
}

QWidget* ui::ProjectDialog::makeCreatePage(Mode mode)
{
	auto* page = new QWidget(this);
	auto* v = new QVBoxLayout(page);
	v->setContentsMargins(0, 0, 0, 0);
	v->setSpacing(8);
	v->addWidget(makeLabel(Lang::getText("PROJECT_NAME"), "Muted", page));

	auto* row = new QHBoxLayout;
	row->setSpacing(8);

	m_name = new LineEdit(page);
	m_name->setObjectName(QStringLiteral("ProjectName"));
	m_name->setMaxLength(constants::MAX_PROJECT_NAME_LENGTH);
	m_name->setPlaceholderText(Lang::getText("PROJECT_NAME_PLACEHOLDER"));
	row->addWidget(m_name, 1);

	auto* create = makeButton("CREATE", "Accent", page);
	row->addWidget(create);
	v->addLayout(row);

	if (mode == Start)
	{
		v->addStretch();
	}
	const auto request = [this] { emit createRequested(m_name->text().trimmed()); };
	connect(create, &QPushButton::clicked, this, request);
	connect(m_name, &QLineEdit::returnPressed, this, request);

	return page;
}

QWidget* ui::ProjectDialog::makeOpenPage()
{
	auto* page = new QWidget(this);
	auto* v = new QVBoxLayout(page);
	v->setContentsMargins(0, 0, 0, 0);
	v->setSpacing(8);

	m_search = new LineEdit(page);
	m_search->setPlaceholderText(Lang::getText("SEARCH_PLACEHOLDER"));
	m_search->setClearButtonEnabled(true);
	v->addWidget(m_search);

	m_list = new QListWidget(page);
	m_list->setObjectName(QStringLiteral("ProjectList"));
	m_list->setSpacing(2);
	v->addWidget(m_list, 1);

	auto* row = new QHBoxLayout;
	auto* remove = makeButton("REMOVE_FROM_LIST", "Danger", page);
	row->addWidget(remove);
	row->addStretch();

	auto* open = makeButton("LOAD", "Accent", page);
	row->addWidget(open);
	v->addLayout(row);

	connect(open, &QPushButton::clicked, this, &ProjectDialog::openCurrent);
	connect(m_list, &QListWidget::itemActivated, this, &ProjectDialog::openCurrent);

	connect(remove, &QPushButton::clicked, this, [this]
		{
			if (const auto* item = m_list->currentItem())
			{
				emit removeRequested(item->data(Qt::UserRole).toString());
			}
		});
	connect(m_search, &QLineEdit::textChanged, this, [this](const QString& text)
		{
			const QString filter = text.trimmed();
			for (int i = 0; i < m_list->count(); ++i)
			{
				auto* item = m_list->item(i);
				item->setHidden(!item->data(Qt::UserRole).toString().contains(filter, Qt::CaseInsensitive));
			}
		});
	return page;
}

void ui::ProjectDialog::openCurrent()
{
	const auto* item = m_list->currentItem();

	if (!item || item->isHidden())
	{
		showError(Lang::getText("PROJECT_LIST_EMPTY"));
		return;
	}
	emit openRequested(item->data(Qt::UserRole).toString());
}

void ui::ProjectDialog::setRoot(const QString& path)
{
	m_rootLabel->setText(QDir::toNativeSeparators(path));
}

void ui::ProjectDialog::setProjects(const QList<ProjectItem>& projects)
{
	m_list->clear();

	for (const ProjectItem& project : projects)
	{
		auto* item = new QListWidgetItem(m_list);
		item->setData(Qt::UserRole, project.name);

		auto* w = makeItem(project, m_list);
		item->setSizeHint(w->sizeHint());
		m_list->setItemWidget(item, w);
	}
	if (m_list->count() > 0)
	{
		m_list->setCurrentRow(0);
	}
	m_search->clear();
	showError(QString());
}

void ui::ProjectDialog::showError(const QString& text)
{
	m_error->setText(text);
	m_error->setVisible(!text.isEmpty());
}
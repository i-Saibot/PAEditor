#include "mainwindow.h"
#include "ui/leftpanel/attachlist.h"
#include "ui/rightpanel/propertiespanel.h"
#include "ui/topbar/topbar.h"
#include "ui/topbar/undoredogroup.h"
#include "ui/topbar/updatebutton.h"
#include "ui/animationpanel.h"
#include "ui/cameramenu.h"
#include "ui/dialogs/updatedialog.h"
#include "ui/sidebar.h"
#include "ui/skinselector.h"
#include "ui/splash.h"
#include "ui/viewport/viewport.h"
#include "languages.h"
#include "previews.h"
#include "updater.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QKeyEvent>
#include <QLineEdit>


namespace
{

constexpr int UPDATE_CHECK_DELAY_MS = 1'500;
constexpr int START_DIALOG_DELAY_MS = 250;

}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
	setWindowTitle(QStringLiteral("PAEditor"));
	resize(1280, 800);

	const QString appDir = QApplication::applicationDirPath();
	m_storage.setRoot(QSettings().value(QStringLiteral("dataRoot"), appDir).toString());

	Updater::cleanupOldExecutable();
	m_updater = new Updater(this);
	ui::UpdateDialog::watch(m_updater, this);

	m_previews = new PreviewRenderer(&m_data, appDir, QDir(appDir).filePath(QStringLiteral("data/cache/previews")), this);

	ui::Splash::step(Lang::getText("LOAD_UI"), 5);

	setupLayout();
	connectEditor();
	connectTopBar();
	connectAttachList();
	connectProperties();
	connectViewport();
	connectViewControls();
	connectAnimation();

	m_topBar->updateButton()->setVersion(Updater::currentVersion());
	m_cameraMenu->apply();
	loadGameData();
	refreshAll();

	QTimer::singleShot(UPDATE_CHECK_DELAY_MS, this, [this] { m_updater->check(false); });

	qApp->installEventFilter(this);
}

void MainWindow::setupLayout()
{
	auto* leftWrap = new QWidget;
	auto* leftLayout = new QVBoxLayout(leftWrap);
	leftLayout->setContentsMargins(8, 8, 0, 8);

	m_attachList = new ui::AttachList(leftWrap);
	leftLayout->addWidget(m_attachList);
	leftWrap->setMinimumWidth(320);

	auto* rightWrap = new QWidget;
	auto* rightLayout = new QVBoxLayout(rightWrap);
	rightLayout->setContentsMargins(0, 8, 8, 8);

	m_properties = new ui::PropertiesPanel(rightWrap);
	rightLayout->addWidget(m_properties);
	rightWrap->setMinimumWidth(310);

	auto* splitter = new QSplitter(Qt::Horizontal);
	splitter->addWidget(leftWrap);
	splitter->addWidget(makeCenter());
	splitter->addWidget(rightWrap);
	splitter->setStretchFactor(0, 0);
	splitter->setStretchFactor(1, 1);
	splitter->setStretchFactor(2, 0);
	splitter->setSizes({ 330, 630, 320 });
	splitter->setHandleWidth(8);
	splitter->setChildrenCollapsible(false);

	auto* root = new QWidget;
	auto* rootLayout = new QVBoxLayout(root);
	rootLayout->setContentsMargins(0, 0, 0, 0);
	rootLayout->setSpacing(0);

	m_topBar = new ui::TopBar(root);
	rootLayout->addWidget(m_topBar);
	rootLayout->addWidget(splitter, 1);

	setCentralWidget(root);
	setFocusPolicy(Qt::ClickFocus);
}

QWidget* MainWindow::makeCenter()
{
	auto* center = new QWidget;
	auto* root = new QVBoxLayout(center);
	root->setContentsMargins(0, 8, 0, 8);
	root->setSpacing(8);

	m_viewport = new ui::Viewport(center);
	m_viewport->setGameData(&m_data);
	root->addWidget(m_viewport, 1);

	m_skinSelector = new ui::SkinSelector(center);
	m_sideBar = new ui::SideBar(center);
	m_animPanel = new ui::AnimationPanel(center);

	const int panelHeight = m_animPanel->sizeHint().height();
	m_skinSelector->setFixedHeight(panelHeight);
	m_sideBar->setFixedHeight(panelHeight);

	auto* hint = new QLabel(Lang::getText("VIEWPORT_HINT"), center);
	hint->setObjectName(QStringLiteral("ViewportHint"));
	hint->setTextFormat(Qt::PlainText);
	hint->setWordWrap(true);
	hint->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

	auto* toolRow = new QHBoxLayout;
	toolRow->setContentsMargins(0, 0, 0, 0);
	toolRow->setSpacing(8);
	toolRow->addWidget(hint, 1);
	toolRow->addWidget(m_skinSelector);
	toolRow->addWidget(m_sideBar);
	toolRow->addStretch(1);

	root->addLayout(toolRow);
	root->addWidget(m_animPanel);

	m_cameraMenu = new ui::CameraMenu(this);
	return center;
}

void MainWindow::loadGameData()
{
	const QString root = QApplication::applicationDirPath();

	GameData::setTranslator([](const char* key) { return Lang::getText(key);});
	QStringList log;

	const bool loaded = m_data.load(root, &log, [](const QString& stage, int percent)
		{
			ui::Splash::step(stage, 20 + percent * 75 / 100);
		});
	if (!loaded)
	{
		ui::Splash::dismiss();
		ui::error(this, windowTitle(), Lang::getText("GAME_FILES_NOT_FOUND").arg(root, log.join('\n')), QStringLiteral("OK"));
		return;
	}
	m_previews->clear();
	statusBar()->showMessage(log.join(QStringLiteral("  |  ")), 8000);
	showSkin(m_skin);
	showAnimation(constants::INVALID_ANIMATION_ID);
}

void MainWindow::showEvent(QShowEvent* e)
{
	QMainWindow::showEvent(e);

	if (!m_firstShow)
	{
		return;
	}
	m_firstShow = false;
	QTimer::singleShot(START_DIALOG_DELAY_MS, this, [this] { showProjectDialog(ui::ProjectDialog::Start); });
}

void MainWindow::closeEvent(QCloseEvent* e)
{
	m_editor.commit();
	QMainWindow::closeEvent(e);
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
	if (event->type() == QEvent::KeyPress)
	{
		const int key = static_cast<QKeyEvent*>(event)->key();

		if (key == Qt::Key_Return || key == Qt::Key_Enter)
		{
			for (auto* w = qobject_cast<QWidget*>(watched); w; w = w->parentWidget())
			{
				if (qobject_cast<QLineEdit*>(w) || qobject_cast<QAbstractSpinBox*>(w) || qobject_cast<QComboBox*>(w))
				{
					QTimer::singleShot(0, w, &QWidget::clearFocus);
					break;
				}
			}
		}
	}
	return QMainWindow::eventFilter(watched, event);
}

void MainWindow::showProjectDialog(ui::ProjectDialog::Mode mode)
{
	ui::ProjectDialog dlg(mode, this);
	refreshProjectDialog(dlg);

	connect(&dlg, &ui::ProjectDialog::rootRequested, &dlg, [this, &dlg]
		{
			const QString path = QFileDialog::getExistingDirectory(&dlg, QString(), m_storage.root());

			if (path.isEmpty())
			{
				return;
			}
			m_editor.close();
			m_storage.setRoot(path);
			QSettings().setValue(QStringLiteral("dataRoot"), m_storage.root());
			refreshProjectDialog(dlg);
		});
	connect(&dlg, &ui::ProjectDialog::createRequested, &dlg, [this, &dlg](const QString& name)
		{
			AttachProject project;
			project.skin = m_skin;
			QString error;

			if (!m_storage.createProject(name, project, &error))
			{
				dlg.showError(error);
				return;
			}
			m_editor.open(name, project);
			dlg.accept();
		});
	connect(&dlg, &ui::ProjectDialog::openRequested, &dlg, [this, &dlg](const QString& name)
		{
			AttachProject project;
			QString error;

			if (!m_storage.loadProject(name, project, &error))
			{
				dlg.showError(error);
				return;
			}
			m_editor.open(name, project);
			dlg.accept();
		});
	connect(&dlg, &ui::ProjectDialog::removeRequested, &dlg, [this, &dlg](const QString& name)
		{
			m_storage.removeFromList(name);
			refreshProjectDialog(dlg);
		});

	dlg.exec();
}

void MainWindow::refreshProjectDialog(ui::ProjectDialog& dlg)
{
	QList<ui::ProjectItem> items;

	for (const QString& name : m_storage.projects())
	{
		ui::ProjectItem item;
		item.name = name;
		item.details = QDir::toNativeSeparators(m_storage.projectFile(name));
		item.exists = m_storage.projectExists(name);
		items.append(item);
	}
	dlg.setRoot(m_storage.root());
	dlg.setProjects(items);
}
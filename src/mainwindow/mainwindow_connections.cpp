#include "mainwindow.h"
#include "ui/leftpanel/attachlist.h"
#include "ui/rightpanel/propertiespanel.h"
#include "ui/topbar/topbar.h"
#include "ui/animationpanel.h"
#include "ui/cameramenu.h"
#include "ui/sidebar.h"
#include "ui/skinselector.h"
#include "ui/viewport/viewport.h"
#include "languages.h"
#include "updater.h"

#include <QCursor>
#include <QShortcut>
#include <QStatusBar>


void MainWindow::connectEditor()
{
	connect(&m_editor, &AttachEditor::changed, this, &MainWindow::refreshAll);
	connect(&m_editor, &AttachEditor::selectionChanged, this, &MainWindow::refreshSelection);
	connect(&m_editor, &AttachEditor::edited, this, &MainWindow::refreshEdited);
	connect(&m_editor, &AttachEditor::historyChanged, this, &MainWindow::refreshHistory);
	connect(&m_editor, &AttachEditor::skinRestored, this, &MainWindow::showSkin);
	connect(&m_editor, &AttachEditor::animationRestored, this, &MainWindow::showAnimation);
}

void MainWindow::connectTopBar()
{
	connect(m_topBar, &ui::TopBar::createRequested, this, [this] { showProjectDialog(ui::ProjectDialog::Create); });
	connect(m_topBar, &ui::TopBar::loadRequested, this, [this] { showProjectDialog(ui::ProjectDialog::Open); });

	connect(m_topBar, &ui::TopBar::closeRequested, this, [this]
		{
			m_editor.close();
			showStatus("PROJECT_CLOSED");
		});
	connect(m_topBar, &ui::TopBar::exportRequested, this, &MainWindow::exportProject);

	connect(m_topBar, &ui::TopBar::undoRequested, this, [this]
		{
			m_viewport->endEdit(true);
			m_editor.undo();
		});
	connect(m_topBar, &ui::TopBar::redoRequested, &m_editor, &AttachEditor::redo);
	connect(m_topBar, &ui::TopBar::updateRequested, this, [this] { m_updater->check(true); });
	connect(m_topBar, &ui::TopBar::languageRequested, this, &MainWindow::changeLanguage);
}

void MainWindow::connectAttachList()
{
	connect(m_attachList, &ui::AttachList::selectionChanged, &m_editor, &AttachEditor::select);
	connect(m_attachList, &ui::AttachList::addRequested, this, &MainWindow::addAttach);
	connect(m_attachList, &ui::AttachList::duplicateRequested, this, &MainWindow::duplicateAttach);
	connect(m_attachList, &ui::AttachList::deleteRequested, this, &MainWindow::removeAttach);
	connect(m_attachList, &ui::AttachList::deleteAllRequested, this, &MainWindow::removeAllAttach);
	connect(m_attachList, &ui::AttachList::noteRequested, this, &MainWindow::editNote);
	connect(m_attachList, &ui::AttachList::symmetryRequested, this, &MainWindow::addSymmetric);
}

void MainWindow::connectProperties()
{
	connect(m_properties, &ui::PropertiesPanel::edited, this, [this](const AttachSlot& before, const AttachSlot& after)
		{
			m_editor.applyEdit(m_editor.current(), before, after);
		});
	connect(m_properties, &ui::PropertiesPanel::objectsRequested, this, &MainWindow::chooseObject);
	connect(m_properties, &ui::PropertiesPanel::colorRequested, this, &MainWindow::pickColor);
	connect(m_properties, &ui::PropertiesPanel::colorListRequested, this, &MainWindow::pickSavedColor);
}

void MainWindow::connectViewport()
{
	connect(m_viewport, &ui::Viewport::slotEdited, this, [this](int i, const AttachSlot& slot)
		{
			const AttachSlot before = m_editor.project().items[size_t(i)];
			m_editor.applyEdit(i, before, slot);
		});
	connect(m_viewport, &ui::Viewport::slotClicked, this, [this](int slot, bool additive)
		{
			if (additive)
			{
				m_editor.toggle(slot);
				return;
			}
			m_editor.select({ slot }, slot);
			refreshList();
		});
	connect(m_viewport, &ui::Viewport::emptyClicked, this, [this] { m_editor.setCurrent(-1); });

	connect(m_viewport, &ui::Viewport::boneClicked, this, [this](int bone)
		{
			if (m_editor.moveToBone(bone))
			{
				statusBar()->showMessage(Lang::getText("MOVED_TO_BONE").arg(Lang::getBoneName(bone)), 3'000);
			}
		});
	connect(m_viewport, &ui::Viewport::editStarted, &m_editor, &AttachEditor::beginViewportEdit);

	connect(m_viewport, &ui::Viewport::editFinished, this, [this](bool apply)
		{
			m_editor.finishViewportEdit(apply);
			showStatus(apply ? "CHANGES_APPLIED" : "EDIT_CANCELED", 2'500);
		});
	connect(m_viewport, &ui::Viewport::deleteRequested, this, &MainWindow::removeAttach);

	connect(m_viewport, &ui::Viewport::boneHovered, this, [this](const QString& name)
		{
			if (name.isEmpty())
			{
				statusBar()->clearMessage();
			}
			else
			{
				statusBar()->showMessage(name);
			}
		});
}

void MainWindow::connectViewControls()
{
	connect(m_sideBar, &ui::SideBar::showBonesToggled, m_viewport, &ui::Viewport::setShowBones);
	connect(m_sideBar, &ui::SideBar::showGridToggled, m_viewport, &ui::Viewport::setShowGrid);
	connect(m_sideBar, &ui::SideBar::viewRequested, m_viewport, &ui::Viewport::setView);

	connect(m_sideBar, &ui::SideBar::cameraRequested, this, [this]
		{
			const QSize size = m_cameraMenu->sizeHint();
			m_cameraMenu->popup(QCursor::pos() - QPoint(size.width() + 16, size.height() / 2));
		});
	connect(m_cameraMenu, &ui::CameraMenu::flySpeedChanged, m_viewport, &ui::Viewport::setFlySpeed);
	connect(m_cameraMenu, &ui::CameraMenu::lookSensitivityChanged, m_viewport, &ui::Viewport::setLookSensitivity);

	connect(m_skinSelector, &ui::SkinSelector::chooseSkinRequested, this, &MainWindow::chooseSkin);
	connect(m_skinSelector, &ui::SkinSelector::stepSkinRequested, this, &MainWindow::stepSkin);
	connect(m_skinSelector, &ui::SkinSelector::applySkinRequested, this, &MainWindow::selectSkin);
}

void MainWindow::connectAnimation()
{
	connect(m_animPanel, &ui::AnimationPanel::animationRequested, this, &MainWindow::chooseAnimation);

	connect(m_animPanel, &ui::AnimationPanel::resetRequested, this, [this]
		{
			selectAnimation(constants::INVALID_ANIMATION_ID);
		});
	connect(m_animPanel, &ui::AnimationPanel::playToggled, this, [this]
		{
			m_viewport->setPlaying(!m_viewport->isPlaying());
			m_animPanel->setPlaying(m_viewport->isPlaying());
		});
	connect(m_animPanel, &ui::AnimationPanel::seekRequested, this, [this](float value)
		{
			m_viewport->setTime(m_viewport->duration() * value);
		});
	connect(m_animPanel, &ui::AnimationPanel::speedChanged, m_viewport, &ui::Viewport::setSpeed);
	connect(m_animPanel, &ui::AnimationPanel::inPlaceToggled, m_viewport, &ui::Viewport::setInPlace);
	connect(m_viewport, &ui::Viewport::animationTimeChanged, m_animPanel, &ui::AnimationPanel::setTime);
}
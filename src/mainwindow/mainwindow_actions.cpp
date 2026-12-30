#include "mainwindow.h"
#include "ui/leftpanel/attachlist.h"
#include "ui/rightpanel/propertiespanel.h"
#include "ui/topbar/topbar.h"
#include "ui/topbar/undoredogroup.h"
#include "ui/animationpanel.h"
#include "ui/dialogs/animationsdialog.h"
#include "ui/dialogs/colors/colorpickerdialog.h"
#include "ui/dialogs/colors/colorsdialog.h"
#include "ui/dialogs/objectsdialog.h"
#include "ui/dialogs/skinsdialog.h"
#include "ui/dialogs/symmetrydialog.h"
#include "ui/skinselector.h"
#include "ui/viewport/viewport.h"
#include "languages.h"

#include <QApplication>
#include <QDir>
#include <QInputDialog>
#include <QLineEdit>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>

#include <algorithm>


namespace
{

const char* STAND_LIB = "PED";
const char* STAND_ANIM = "IDLE_stance";
constexpr int MODEL_INFO_DELAY_MS = 120;

}

void MainWindow::refreshAll()
{
	const bool on = m_editor.hasProject();

	m_attachList->setEnabled(on);
	m_properties->setEnabled(on);
	m_animPanel->setEnabled(on);
	m_viewport->setSceneVisible(on);
	m_viewport->setMessage(on ? QString() : Lang::getText("NO_PROJECT_MESSAGE"));
	m_topBar->exportButton()->setEnabled(on);

	refreshList();
	refreshSelection();
	refreshHistory();
	setWindowTitle(on ? QStringLiteral("PAEditor - ") + m_editor.name() : QStringLiteral("PAEditor"));
}

void MainWindow::refreshSelection()
{
	m_viewport->setSlots(m_editor.project().items);
	m_viewport->setSelectedSlot(m_editor.current());
	refreshProperties();
}

void MainWindow::refreshEdited(bool listChanged)
{
	m_viewport->setSlots(m_editor.project().items);
	refreshProperties();

	if (listChanged)
	{
		refreshList();
	}
}

void MainWindow::refreshList()
{
	m_attachList->setProject(m_editor.project(), m_editor.current(), m_editor.selection(), [this](int model)
		{
			return modelName(model);
		});
}

void MainWindow::refreshProperties()
{
	m_properties->setSlot(m_editor.current(), m_editor.currentSlot(), int(m_editor.editTargets().size()));
	refreshModelError();
}

void MainWindow::refreshModelError()
{
	const AttachSlot slot = m_editor.currentSlot();

	if (!slot.hasModel())
	{
		m_properties->setModelError(QString());
		return;
	}
	m_properties->setModelError(m_viewport->objectError(slot.model));

	QTimer::singleShot(MODEL_INFO_DELAY_MS, this, [this]
		{
			const AttachSlot current = m_editor.currentSlot();

			if (current.hasModel())
			{
				m_properties->setModelError(m_viewport->objectError(current.model));
			}
		});
}

void MainWindow::refreshHistory()
{
	m_topBar->history()->setUndoEnabled(m_editor.canUndo());
	m_topBar->history()->setRedoEnabled(m_editor.canRedo());
}

QString MainWindow::modelName(int model) const
{
	const ModelDef* d = m_data.objectDef(model);
	return d ? d->model : QString();
}

void MainWindow::showStatus(const char* key, int timeoutMs)
{
	statusBar()->showMessage(Lang::getText(key), timeoutMs);
}

bool MainWindow::confirm(const QString& question)
{
	return ui::ask(this, windowTitle(), question, Lang::getText("YES"), Lang::getText("NO"));
}

void MainWindow::addAttach()
{
	if (!m_editor.add())
	{
		showStatus("NO_FREE_SLOTS");
		return;
	}
	chooseObject();
}

void MainWindow::duplicateAttach()
{
	if (!m_editor.currentSlot().used)
	{
		showStatus("NO_ATTACH");
		return;
	}
	showStatus(m_editor.duplicate() ? "DUPLICATED" : "NO_SLOT_FOR_DUPLICATE");
}

void MainWindow::removeAttach()
{
	const int count = int(m_editor.editTargets().size());

	if (count == 0)
	{
		return;
	}
	if (!confirm(count > 1 ? Lang::getText("ASK_DELETE_SELECTED").arg(count) : Lang::getText("ASK_DELETE_ONE")))
	{
		return;
	}
	m_editor.removeSelected();
	showStatus("DELETED", 3000);
}

void MainWindow::removeAllAttach()
{
	if (m_editor.project().usedCount() == 0 || !confirm(Lang::getText("ASK_DELETE_ALL")))
	{
		return;
	}
	m_editor.removeAll();
	showStatus("ALL_DELETED", 3000);
}

void MainWindow::editNote()
{
	const AttachSlot slot = m_editor.currentSlot();

	if (!slot.used)
	{
		return;
	}
	QInputDialog dlg(this);
	dlg.setWindowTitle(Lang::getText(slot.note.isEmpty() ? "ADD_COMMENT" : "EDIT_COMMENT"));
	dlg.setLabelText(Lang::getText("COMMENT_PROMPT").arg(m_editor.current()).arg(constants::MAX_NOTE_LENGTH));
	dlg.setTextValue(slot.note);

	if (auto* edit = dlg.findChild<QLineEdit*>())
	{
		edit->setMaxLength(constants::MAX_NOTE_LENGTH);
	}
	if (dlg.exec() == QDialog::Accepted)
	{
		m_editor.setNote(dlg.textValue());
	}
}

void MainWindow::addSymmetric()
{
	if (!m_editor.currentSlot().hasModel())
	{
		showStatus("SELECT_OBJECT_FIRST");
		return;
	}
	const int target = m_editor.project().freeSlot();

	if (target < 0)
	{
		showStatus("NO_SLOT_FOR_SYMMETRY", 5'000);
		return;
	}
	ui::SymmetryDialog dlg(this);
	const auto preview = [this, target](SymmetryType type)
		{
			m_viewport->setSlots(m_editor.symmetryPreview(target, type));
		};
	connect(&dlg, &ui::SymmetryDialog::typeChanged, this, preview);
	preview(dlg.type());

	if (dlg.exec() != QDialog::Accepted)
	{
		m_viewport->setSlots(m_editor.project().items);
		return;
	}
	m_editor.addSymmetric(target, dlg.type(), dlg.note());
}

void MainWindow::chooseObject()
{
	const AttachSlot before = m_editor.currentSlot();

	if (!before.used)
	{
		return;
	}
	ui::ObjectsDialog dlg(&m_storage, m_previews, before.model, this);

	if (dlg.exec() != QDialog::Accepted)
	{
		return;
	}
	if (dlg.manualRequested())
	{
		m_editor.replaceCurrent(dlg.manualSlot());
		return;
	}
	AttachSlot after = before;
	after.model = dlg.model();
	m_editor.applyEdit(m_editor.current(), before, after);
}

void MainWindow::chooseSkin()
{
	ui::SkinsDialog dlg(m_previews, m_skin, [this](int id) { selectSkin(id, true); }, this);
	dlg.exec();
}

void MainWindow::chooseAnimation()
{
	ui::AnimationsDialog dlg(&m_storage, m_editor.project().animation, this);

	if (dlg.exec() == QDialog::Accepted)
	{
		selectAnimation(dlg.animation());
	}
}

void MainWindow::pickColor(int which)
{
	const AttachSlot slot = m_editor.currentSlot();
	ui::ColorPickerDialog dlg(&m_storage, which == 0 ? slot.color1 : slot.color2, this);

	if (dlg.exec() == QDialog::Accepted)
	{
		m_editor.setColor(which, dlg.color());
	}
	else if (dlg.removeRequested())
	{
		m_editor.setColor(which, 0);
	}
}

void MainWindow::pickSavedColor(int which)
{
	ui::ColorsDialog dlg(&m_storage, this);
	quint32 color;

	if (dlg.exec() == QDialog::Accepted && hexToColor(dlg.hex(), color))
	{
		m_editor.setColor(which, color);
	}
}

void MainWindow::showSkin(int id)
{
	m_skin = std::clamp(id, constants::MIN_ID_SKIN, constants::MAX_ID_SKIN);
	m_skinSelector->setSkin(m_skin);
	QString error;

	if (!m_viewport->setSkin(m_skin, &error))
	{
		statusBar()->showMessage(error, 6'000);
	}
}

void MainWindow::selectSkin(int id, bool record)
{
	showSkin(id);

	if (record && m_editor.hasProject())
	{
		m_editor.setSkin(m_skin);
	}
}

void MainWindow::stepSkin(int dir, bool exportAfter)
{
	selectSkin(m_data.nextSkin(m_skin, dir), true);

	if (exportAfter)
	{
		m_editor.commit();
		exportProject();
	}
}

void MainWindow::showAnimation(int index)
{
	QString lib, name;
	std::shared_ptr<IfpLibrary> ifp;
	int animIndex = -1;

	if (index > 0 && samp_animations::split(index, lib, name))
	{
		QString error;
		ifp = m_data.animLibrary(lib, &error);
		animIndex = ifp ? ifp->indexOf(name) : -1;

		if (animIndex < 0)
		{
			statusBar()->showMessage(Lang::getText("ANIM_NOT_IN_GAME_FILES").arg(lib, name), 6000);
		}
	}
	const auto standLib = m_data.animLibrary(QString::fromLatin1(STAND_LIB));
	const int standIndex = standLib ? standLib->indexOf(QString::fromLatin1(STAND_ANIM)) : -1;

	if (animIndex < 0)
	{
		ifp = standLib;
		animIndex = standIndex;
	}
	m_viewport->setBasePose(standLib, standIndex);
	m_viewport->setAnimation(ifp, animIndex);
	m_viewport->setPlaying(true);
	m_animPanel->setPlaying(true);
	m_animPanel->setAnimationName(index > 0 ? samp_animations::fullName(index) : Lang::getText("ABSENT"));
}

void MainWindow::selectAnimation(int index)
{
	showAnimation(index);

	if (m_editor.hasProject())
	{
		m_editor.setAnimation(index);
	}
}

void MainWindow::exportProject()
{
	if (!m_editor.hasProject())
	{
		showStatus("NO_ACTIVE_PROJECT");
		return;
	}
	const auto& items = m_editor.project().items;

	if (std::none_of(items.begin(), items.end(), [](const AttachSlot& s) { return s.hasModel(); }))
	{
		showStatus("SELECT_OBJECT_FIRST_PROPS");
		return;
	}
	QString skinName, skinTxd;

	if (!m_data.skinModel(m_editor.project().skin, skinName, skinTxd))
	{
		skinName.clear();
	}
	if (skinName == GameData::playerModelName())
	{
		skinName = QStringLiteral("player");
	}
	QString path, error;

	if (!m_storage.exportProject(m_editor.name(), m_editor.project(), skinName, &path, &error))
	{
		ui::error(this, windowTitle(), error, QStringLiteral("OK"));
		return;
	}
	statusBar()->showMessage(Lang::getText("EXPORTED").arg(QDir::toNativeSeparators(path)), 6000);
}

void MainWindow::changeLanguage(const QString& file)
{
	QSettings().setValue(QStringLiteral("language"), file);

	if (file == Lang::currentFile() || !confirm(Lang::getText("LANGUAGE_RESTART")))
	{
		return;
	}
	m_editor.commit();
	QProcess::startDetached(QApplication::applicationFilePath(), QApplication::arguments().mid(1));
	QApplication::quit();
}
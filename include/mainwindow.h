#pragma once

#include "ui/dialogs/projectdialog.h"
#include "attach/attacheditor.h"
#include "gamedata.h"
#include "storage/paestorage.h"

#include <QMainWindow>


class PreviewRenderer;
class Updater;

namespace ui
{

class AnimationPanel;
class AttachList;
class CameraMenu;
class PropertiesPanel;
class SideBar;
class SkinSelector;
class TopBar;
class Viewport;

}

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	explicit MainWindow(QWidget* parent = nullptr);

protected:
	void showEvent(QShowEvent* e) override;
	void closeEvent(QCloseEvent* e) override;
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	void setupLayout();
	QWidget* makeCenter();
	void loadGameData();

	void connectEditor();
	void connectTopBar();
	void connectAttachList();
	void connectProperties();
	void connectViewport();
	void connectViewControls();
	void connectAnimation();

	void showProjectDialog(ui::ProjectDialog::Mode mode);
	void refreshProjectDialog(ui::ProjectDialog& dlg);

	void refreshAll();
	void refreshSelection();
	void refreshEdited(bool listChanged);
	void refreshList();
	void refreshProperties();
	void refreshModelError();
	void refreshHistory();

	QString modelName(int model) const;
	void showStatus(const char* key, int timeoutMs = 4'000);
	bool confirm(const QString& question);

	void addAttach();
	void duplicateAttach();
	void removeAttach();
	void removeAllAttach();
	void editNote();
	void addSymmetric();
	void chooseObject();
	void chooseSkin();
	void chooseAnimation();
	void pickColor(int which);
	void pickSavedColor(int which);
	void showSkin(int id);
	void showAnimation(int index);
	void selectSkin(int id, bool record);
	void stepSkin(int dir, bool exportAfter);
	void selectAnimation(int index);
	void exportProject();
	void changeLanguage(const QString& file);

	PaeStorage m_storage;
	GameData m_data;
	AttachEditor m_editor{ m_storage };

	ui::TopBar* m_topBar = nullptr;
	ui::AttachList* m_attachList = nullptr;
	ui::Viewport* m_viewport = nullptr;
	ui::SideBar* m_sideBar = nullptr;
	ui::SkinSelector* m_skinSelector = nullptr;
	ui::AnimationPanel* m_animPanel = nullptr;
	ui::PropertiesPanel* m_properties = nullptr;
	ui::CameraMenu* m_cameraMenu = nullptr;
	PreviewRenderer* m_previews = nullptr;
	Updater* m_updater = nullptr;

	int m_skin = constants::DEFAULT_SKIN;
	bool m_firstShow = true;
};
#pragma once

#include "ui/dialogs/dialog.h"
#include "storage/paestorage.h"
#include "constants.h"


class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;

class PaeStorage;
class PreviewRenderer;

namespace ui
{

class ModelGrid;

class ObjectsDialog : public Dialog
{
	Q_OBJECT

public:
	ObjectsDialog(PaeStorage* storage, PreviewRenderer* previews, int current, QWidget* parent = nullptr);
	~ObjectsDialog() override;

	int model() const;
	bool manualRequested() const;
	AttachSlot manualSlot() const;

private:
	QWidget* makeSpecifyPage(int current);
	QWidget* makeModelCard(QWidget* parent, int current);
	QWidget* makeManualCard(QWidget* parent);

	void reload();
	void choose(int model);
	void addModel(int model);
	void removeCurrent();
	void createManual();
	void updateButtons();
	void showError(const QString& text);
	ModelGrid* currentGrid() const;
	int inputModel() const;
	bool validateManual();

	PaeStorage* m_storage = nullptr;
	PreviewRenderer* m_previews = nullptr;

	QTabWidget* m_tabs = nullptr;
	ModelGrid* m_saved = nullptr;
	ModelGrid* m_custom = nullptr;
	ModelGrid* m_standard = nullptr;

	QLineEdit* m_input = nullptr;
	QPlainTextEdit* m_manualText = nullptr;
	QLineEdit* m_manualNote = nullptr;
	QLabel* m_manualStatus = nullptr;
	QLabel* m_error = nullptr;

	QPushButton* m_remove = nullptr;
	QPushButton* m_addSelected = nullptr;
	QPushButton* m_setSelected = nullptr;

	AttachSlot m_manualSlot;
	bool m_manual = false;
	int m_result = constants::INVALID_MODEL_ID;
};

}
#pragma once

#include <QWidget>


class QPushButton;

namespace ui
{

class UndoRedoGroup;
class UpdateButton;
class LanguageButton;

class TopBar : public QWidget
{
	Q_OBJECT

public:
	explicit TopBar(QWidget* parent = nullptr);

	QPushButton* exportButton() const;
	UndoRedoGroup* history() const;
	UpdateButton* updateButton() const;
	LanguageButton* languageButton() const;

signals:
	void createRequested();
	void loadRequested();
	void closeRequested();
	void exportRequested();
	void undoRequested();
	void redoRequested();
	void updateRequested();
	void languageRequested(const QString& file);

private:
	QPushButton* m_exportButton = nullptr;
	UndoRedoGroup* m_history = nullptr;
	UpdateButton* m_updateButton = nullptr;
	LanguageButton* m_languageButton = nullptr;
};

}
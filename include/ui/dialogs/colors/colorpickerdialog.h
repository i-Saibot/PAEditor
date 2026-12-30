#pragma once

#include "ui/dialogs/dialog.h"

#include <QColor>


class QLineEdit;
class QPushButton;
class QTimer;
class QVBoxLayout;
class PaeStorage;

namespace ui
{

class ColorPickerDialog : public Dialog
{
	Q_OBJECT

public:
	ColorPickerDialog(PaeStorage* storage, quint32 current, QWidget* parent = nullptr);

	quint32 color() const;
	bool removeRequested() const;

protected:
	void keyPressEvent(QKeyEvent* e) override;
	void mousePressEvent(QMouseEvent* e) override;

private:
	enum class Source { None, Area, Hue, Hex };

	QWidget* makePicker();
	QVBoxLayout* makeSide();
	QWidget* makePalette();
	void makeFooter(bool removable);

	void setHsv(int h, int s, int v, Source source);
	void setColor(const QColor& c, Source source);
	void saveColor();
	void updateSaveButton();
	void startScreenPick();
	void stopScreenPick(bool apply);

	PaeStorage* m_storage = nullptr;
	int m_h = 0;
	int m_s = 0;
	int m_v = 255;
	QWidget* m_area = nullptr;
	QWidget* m_hue = nullptr;
	QWidget* m_preview = nullptr;
	QLineEdit* m_hex = nullptr;
	QPushButton* m_save = nullptr;
	QTimer* m_pickTimer = nullptr;
	QColor m_beforePick;
	bool m_picking = false;
	bool m_remove = false;
};

}
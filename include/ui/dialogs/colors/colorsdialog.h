#pragma once

#include "ui/dialogs/dialog.h"


class QLabel;
class QLineEdit;
class QListWidget;
class PaeStorage;

namespace ui
{

class ColorsDialog : public Dialog
{
	Q_OBJECT

public:
	ColorsDialog(PaeStorage* storage, QWidget* parent = nullptr);
	QString hex() const;

private:
	void reload();
	void addColor();
	void removeColor();
	void applyColor();
	bool readHex(QString& hex);

	PaeStorage* m_storage = nullptr;
	QListWidget* m_list = nullptr;
	QLineEdit* m_input = nullptr;
	QLabel* m_error = nullptr;
	QString m_result;
};

}
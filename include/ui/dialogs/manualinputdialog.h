#pragma once

#include "ui/dialogs/dialog.h"
#include "storage/paestorage.h"


class QLabel;
class QLineEdit;
class QPlainTextEdit;

namespace ui
{

class ManualInputDialog : public Dialog
{
	Q_OBJECT

public:
	explicit ManualInputDialog(QWidget* parent = nullptr);
	AttachSlot slot() const;

private:
	void validate();
	void create();

	QPlainTextEdit* m_text = nullptr;
	QLineEdit* m_note = nullptr;
	QLabel* m_status = nullptr;
	AttachSlot m_slot;
	bool m_valid = false;
};

}
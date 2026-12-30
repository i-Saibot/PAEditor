#pragma once

#include "ui/dialogs/dialog.h"
#include "attach/attachments.h"


class QLineEdit;

namespace ui
{

class SymmetryDialog : public Dialog
{
	Q_OBJECT

public:
	explicit SymmetryDialog(QWidget* parent = nullptr);

	SymmetryType type() const;
	QString note() const;

signals:
	void typeChanged(SymmetryType type);

private:
	QWidget* makeTypes();

	SymmetryType m_type = SymmetryType::X;
	QLineEdit* m_note = nullptr;
};

}
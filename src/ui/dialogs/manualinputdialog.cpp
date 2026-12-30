#include "ui/dialogs/manualinputdialog.h"
#include "ui/dialogs/dialogutils.h"
#include "ui/lineedit.h"
#include "languages.h"
#include "constants.h"

#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>


ui::ManualInputDialog::ManualInputDialog(QWidget* parent) : Dialog(Lang::getText("MANUAL_INPUT_TITLE"), parent)
{
	setMinimumWidth(620);

	auto* hint = makeLabel(Lang::getText("MANUAL_INPUT_HINT"), "Muted", this);
	hint->setWordWrap(true);
	hint->ensurePolished();
	content()->addWidget(hint);

	m_text = new PlainTextEdit(this);
	m_text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
	m_text->setPlaceholderText(QString(constants::EXAMPLE_FOR_INPUT));
	m_text->setFixedHeight(90);

	content()->addWidget(m_text);
	content()->addWidget(makeLabel(Lang::getText("COMMENT"), "Section", this));

	m_note = new LineEdit(this);
	m_note->setMaxLength(constants::MAX_NOTE_LENGTH);
	content()->addWidget(m_note);

	m_status = makeLabel(QString(), "Muted", this);
	m_status->setWordWrap(true);

	content()->addWidget(m_status);
	content()->addWidget(makeSeparator(this));

	auto* row = new QHBoxLayout;
	row->setSpacing(8);
	row->addStretch();

	auto* ok = makeButton("CREATE", "Accent", this);
	ok->setDefault(true);
	row->addWidget(ok);

	auto* cancel = makeButton("CANCEL", "", this);
	row->addWidget(cancel);
	content()->addLayout(row);

	connect(m_text, &QPlainTextEdit::textChanged, this, &ManualInputDialog::validate);
	connect(ok, &QPushButton::clicked, this, &ManualInputDialog::create);
	connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
}

AttachSlot ui::ManualInputDialog::slot() const
{
	return m_slot;
}

void ui::ManualInputDialog::create()
{
	validate();

	if (!m_valid)
	{
		return;
	}
	m_slot.note = m_note->text().trimmed();
	accept();
}

void ui::ManualInputDialog::validate()
{
	QString err;
	AttachSlot s;
	m_valid = parseAttachInput(m_text->toPlainText(), s, nullptr, &err);

	if (m_valid && !isValidObjectModel(s.model))
	{
		m_valid = false;
		err = Lang::getText("INVALID_OBJECT_MODEL_SET");
	}
	if (m_valid)
	{
		m_slot = s;
		setStyleName(m_status, "Muted");
		m_status->setText(Lang::getText("OBJECT_BONE_INFO").arg(s.model).arg(Lang::getBoneName(s.bone)));
	}
	else
	{
		setStyleName(m_status, "Error");
		m_status->setText(m_text->toPlainText().trimmed().isEmpty() ? QString() : err);
	}
}
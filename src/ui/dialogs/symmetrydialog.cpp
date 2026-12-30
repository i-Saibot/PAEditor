#include "ui/dialogs/symmetrydialog.h"
#include "ui/dialogs/dialogutils.h"
#include "ui/lineedit.h"
#include "languages.h"
#include "constants.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>


ui::SymmetryDialog::SymmetryDialog(QWidget* parent) : Dialog(Lang::getText("SYMMETRY"), parent)
{
	content()->addWidget(makeLabel(Lang::getText("SYMMETRY_HINT"), "Muted", this));
	content()->addWidget(makeLabel(Lang::getText("INVERT"), "Section", this));
	content()->addWidget(makeTypes());
	content()->addWidget(makeLabel(Lang::getText("COMMENT"), "Section", this));

	m_note = new LineEdit(this);
	m_note->setMaxLength(constants::MAX_NOTE_LENGTH);

	content()->addWidget(m_note);
	content()->addWidget(makeSeparator(this));

	auto* row = new QHBoxLayout;
	row->setSpacing(8);
	row->addStretch();

	auto* save = makeButton("SAVE", "Accent", this);
	save->setDefault(true);
	row->addWidget(save);

	auto* cancel = makeButton("CANCEL", "", this);
	row->addWidget(cancel);

	content()->addLayout(row);

	connect(save, &QPushButton::clicked, this, &QDialog::accept);
	connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
}

SymmetryType ui::SymmetryDialog::type() const
{
	return m_type;
}

QWidget* ui::SymmetryDialog::makeTypes()
{
	auto* page = new QWidget(this);
	auto* row = new QHBoxLayout(page);
	row->setContentsMargins(0, 0, 0, 0);

	auto* group = new QButtonGroup(this);

	const std::pair<const char*, SymmetryType> types[] =
	{
		{ "X",	 SymmetryType::X },
		{ "Y",	 SymmetryType::Y },
		{ "Z",	 SymmetryType::Z },
		{ "R",	 SymmetryType::R },
		{ "XY",	 SymmetryType::XY },
		{ "YZ",	 SymmetryType::YZ },
		{ "ZX",	 SymmetryType::ZX },
	};
	for (const auto& [text, type] : types)
	{
		auto* b = new QPushButton(QString::fromLatin1(text), page);
		b->setAutoDefault(false);
		b->setCheckable(true);
		b->setChecked(type == m_type);
		b->setMinimumWidth(44);
		b->setToolTip(Lang::getText(type == SymmetryType::R ? "ROTATION_ONLY" : "OFFSET_AND_ROTATION"));
		group->addButton(b, int(type));
		row->addWidget(b);
	}
	connect(group, &QButtonGroup::idClicked, this, [this](int id)
		{
			m_type = static_cast<SymmetryType>(id);
			emit typeChanged(m_type);
		});
	return page;
}

QString ui::SymmetryDialog::note() const
{
	return m_note->text().trimmed();
}
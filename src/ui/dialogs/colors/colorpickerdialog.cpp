#include "ui/dialogs/colors/colorpickerdialog.h"
#include "ui/dialogs/dialogutils.h"
#include "ui/lineedit.h"
#include "languages.h"
#include "storage/paestorage.h"
#include "ui/colorwidgets.h"

#include <QColorDialog>
#include <QCursor>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>


namespace
{

constexpr int PICK_INTERVAL_MS = 30;
constexpr int PALETTE_HUE_COLUMNS = 8;
constexpr int PALETTE_SHADES = 6;
constexpr int PALETTE_BLOCKS = 2;

}

ui::ColorPickerDialog::ColorPickerDialog(PaeStorage* storage, quint32 current, QWidget* parent)
	: Dialog(Lang::getText("PALETTE"), parent), m_storage(storage)
{
	layout()->setSizeConstraint(QLayout::SetFixedSize);

	content()->addWidget(makePicker());
	content()->addWidget(makeSeparator(this));
	content()->addWidget(makePalette());

	makeFooter(current != 0);

	m_pickTimer = new QTimer(this);
	m_pickTimer->setInterval(PICK_INTERVAL_MS);

	connect(m_pickTimer, &QTimer::timeout, this, [this]
		{
			const QColor c = grabScreenColor(QCursor::pos());

			if (c.isValid())
			{
				setColor(c, Source::None);
			}
		});
	setColor(current ? QColor::fromRgb(current | 0xFF000000u) : QColor(Qt::white), Source::None);

	m_hex->setFocus();
	m_hex->selectAll();
}

QWidget* ui::ColorPickerDialog::makePicker()
{
	auto* page = new QWidget(this);
	auto* root = new QHBoxLayout(page);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(10);

	auto* area = new SvArea(page);
	auto* hue = new HueBar(page);
	m_area = area;
	m_hue = hue;

	area->changed = [this](int s, int v)
		{
			setHsv(m_h, s, v, Source::Area);
		};
	hue->changed = [this](int h)
		{
			setHsv(h, m_s, m_v, Source::Hue);
		};
	root->addWidget(area);
	root->addWidget(hue);
	root->addSpacing(6);
	root->addLayout(makeSide());
	return page;
}

QVBoxLayout* ui::ColorPickerDialog::makeSide()
{
	auto* side = new QVBoxLayout;
	side->setSpacing(8);

	auto* preview = new ColorPreview(this);
	preview->setFixedWidth(170);
	m_preview = preview;
	side->addWidget(preview);

	auto* hexRow = new QHBoxLayout;
	hexRow->setSpacing(8);
	auto* hexLabel = makeLabel(QStringLiteral("HEX"), "Muted", this);
	m_hex = new LineEdit(this);
	m_hex->setMaxLength(7);

	m_hex->setValidator(
		new QRegularExpressionValidator(
		QRegularExpression(QStringLiteral("#?[0-9A-Fa-f]{0,6}")),
		m_hex)
	);
	hexLabel->setBuddy(m_hex);
	hexRow->addWidget(hexLabel);
	hexRow->addWidget(m_hex, 1);

	side->addLayout(hexRow);
	side->addSpacing(4);

	auto* screenPick = makeButton("PICK_FROM_SCREEN", "", this);
	side->addWidget(screenPick);

	m_save = makeButton("SAVE_COLOR_TO_LIST", "", this);
	side->addWidget(m_save);
	side->addStretch();

	connect(m_hex, &QLineEdit::textEdited, this, [this](const QString& text)
		{
			quint32 c;

			if (hexToColor(text, c))
			{
				setColor(QColor::fromRgb(c), Source::Hex);
			}
		});
	connect(m_hex, &QLineEdit::editingFinished, this, [this] { m_hex->setText(colorToHex(color())); });
	connect(screenPick, &QPushButton::clicked, this, &ColorPickerDialog::startScreenPick);
	connect(m_save, &QPushButton::clicked, this, &ColorPickerDialog::saveColor);
	return side;
}

QWidget* ui::ColorPickerDialog::makePalette()
{
	auto* page = new QWidget(this);
	auto* grid = new QGridLayout(page);
	grid->setContentsMargins(0, 0, 0, 0);
	grid->setSpacing(5);

	for (int col = 0; col < PALETTE_HUE_COLUMNS; ++col)
	{
		for (int row = 0; row < PALETTE_SHADES; ++row)
		{
			const QColor c = QColorDialog::standardColor(col * PALETTE_SHADES + row);
			auto* b = new QToolButton(page);
			b->setFixedSize(22, 22);
			b->setFocusPolicy(Qt::NoFocus);
			b->setCursor(Qt::PointingHandCursor);
			b->setToolTip(colorToHex(c.rgb()));
			b->setObjectName(QStringLiteral("PaletteColors"));
			b->setStyleSheet(QStringLiteral("QToolButton { background: %1; }").arg(c.name()));

			grid->addWidget(b, row / PALETTE_BLOCKS, (row % PALETTE_BLOCKS) * PALETTE_HUE_COLUMNS + col);
			connect(b, &QToolButton::clicked, this, [this, c] { setColor(c, Source::None); });
		}
	}
	return page;
}

void ui::ColorPickerDialog::makeFooter(bool removable)
{
	content()->addWidget(makeSeparator(this));

	auto* row = new QHBoxLayout;
	row->setSpacing(8);

	if (removable)
	{
		auto* remove = makeButton("REMOVE_COLOR", "Danger", this);
		row->addWidget(remove);
		connect(remove, &QPushButton::clicked, this, [this]
			{
				m_remove = true;
				reject();
			});
	}
	row->addStretch();

	auto* ok = makeButton("OK", "Accent", this);
	ok->setDefault(true);
	row->addWidget(ok);

	auto* cancel = makeButton("CANCEL", "", this);
	row->addWidget(cancel);
	content()->addLayout(row);

	connect(ok, &QPushButton::clicked, this, &QDialog::accept);
	connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
}

quint32 ui::ColorPickerDialog::color() const
{
	return 0xFF000000u | (QColor::fromHsv(m_h, m_s, m_v).rgb() & 0xFFFFFFu);
}

bool ui::ColorPickerDialog::removeRequested() const
{
	return m_remove;
}

void ui::ColorPickerDialog::setColor(const QColor& c, Source source)
{
	int h, s, v;
	c.getHsv(&h, &s, &v);
	setHsv(h < 0 ? m_h : h, s, v, source);
}

void ui::ColorPickerDialog::setHsv(int h, int s, int v, Source source)
{
	m_h = h;
	m_s = s;
	m_v = v;

	static_cast<SvArea*>(m_area)->setHsv(h, s, v);
	static_cast<HueBar*>(m_hue)->setHue(h);
	static_cast<ColorPreview*>(m_preview)->setColor(QColor::fromHsv(h, s, v));

	if (source != Source::Hex)
	{
		m_hex->setText(colorToHex(color()));
	}
	updateSaveButton();
}

void ui::ColorPickerDialog::saveColor()
{
	auto list = m_storage->colors();
	list << colorToHex(color());
	m_storage->setColors(list);
	updateSaveButton();
}

void ui::ColorPickerDialog::updateSaveButton()
{
	const bool exists = m_storage->colors().contains(colorToHex(color()), Qt::CaseInsensitive);
	m_save->setEnabled(!exists);
	m_save->setText(Lang::getText(exists ? "COLOR_IN_LIST" : "SAVE_COLOR_TO_LIST"));
}

void ui::ColorPickerDialog::startScreenPick()
{
	if (m_picking)
	{
		return;
	}
	m_picking = true;
	m_beforePick = QColor::fromRgb(color());
	grabMouse(Qt::CrossCursor);
	grabKeyboard();
	m_pickTimer->start();
}

void ui::ColorPickerDialog::stopScreenPick(bool apply)
{
	if (!m_picking)
	{
		return;
	}
	m_picking = false;
	m_pickTimer->stop();
	releaseMouse();
	releaseKeyboard();

	if (!apply)
	{
		setColor(m_beforePick, Source::None);
		return;
	}
	const QColor c = grabScreenColor(QCursor::pos());

	if (c.isValid())
	{
		setColor(c, Source::None);
	}
}

void ui::ColorPickerDialog::keyPressEvent(QKeyEvent* e)
{
	if (!m_picking)
	{
		Dialog::keyPressEvent(e);
		return;
	}
	if (e->key() == Qt::Key_Escape)
	{
		stopScreenPick(false);
	}
	else if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
	{
		stopScreenPick(true);
	}
}

void ui::ColorPickerDialog::mousePressEvent(QMouseEvent* e)
{
	if (m_picking)
	{
		stopScreenPick(e->button() == Qt::LeftButton);
		return;
	}
	Dialog::mousePressEvent(e);
}
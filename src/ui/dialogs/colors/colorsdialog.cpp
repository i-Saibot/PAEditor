#include "ui/dialogs/colors/colorsdialog.h"
#include "ui/dialogs/dialogutils.h"
#include "ui/lineedit.h"
#include "languages.h"
#include "storage/paestorage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>


namespace
{
	
constexpr int SWATCH_SIZE = 28;

QIcon colorIcon(const QString& hex)
{
	quint32 argb = 0;
	hexToColor(hex, argb);

	QPixmap pm(SWATCH_SIZE, SWATCH_SIZE);
	pm.fill(Qt::transparent);

	QPainter p(&pm);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(QColor(0x3D, 0x3D, 0x3D));
	p.setBrush(QColor::fromRgb(argb));
	p.drawRoundedRect(QRectF(0.5, 0.5, SWATCH_SIZE - 1, SWATCH_SIZE - 1), 4, 4);
	return QIcon(pm);
}

}

ui::ColorsDialog::ColorsDialog(PaeStorage* storage, QWidget* parent)
	: Dialog(Lang::getText("COLORS"), parent), m_storage(storage)
{
	setMinimumSize(380, 440);
	content()->addWidget(makeLabel(Lang::getText("HEX_CODE"), "Section", this));

	auto* root = new QHBoxLayout;
	root->setSpacing(8);

	m_input = new LineEdit(this);
	m_input->setMaxLength(7);
	m_input->setPlaceholderText(QStringLiteral("FF0000"));
	root->addWidget(m_input, 1);

	auto* add = makeButton("ADD_TO_LIST", "", this);
	root->addWidget(add);

	content()->addLayout(root);
	content()->addWidget(makeLabel(Lang::getText("COLOR_LIST"), "Section", this));

	m_list = new QListWidget(this);
	m_list->setViewMode(QListView::IconMode);
	m_list->setIconSize(QSize(28, 28));
	m_list->setGridSize(QSize(80, 56));
	m_list->setResizeMode(QListView::Adjust);
	m_list->setMovement(QListView::Static);

	content()->addWidget(m_list, 1);

	m_error = makeErrorLabel(this);

	content()->addWidget(m_error);
	content()->addWidget(makeSeparator(this));

	auto* row = new QHBoxLayout;
	row->setSpacing(8);

	auto* remove = makeButton("REMOVE_FROM_LIST", "Danger", this);
	row->addWidget(remove);
	row->addStretch();

	auto* apply = makeButton("APPLY", "Accent", this);
	row->addWidget(apply);

	auto* cancel = makeButton("CANCEL", "", this);
	row->addWidget(cancel);

	content()->addLayout(row);

	connect(add, &QPushButton::clicked, this, &ColorsDialog::addColor);
	connect(m_input, &QLineEdit::returnPressed, this, &ColorsDialog::addColor);
	connect(remove, &QPushButton::clicked, this, &ColorsDialog::removeColor);
	connect(apply, &QPushButton::clicked, this, &ColorsDialog::applyColor);
	connect(cancel, &QPushButton::clicked, this, &QDialog::reject);

	connect(m_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* item)
		{
			if (item)
			{
				m_input->setText(item->text());
			}
		});
	connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item)
		{
			m_result = item->text().toUpper();
			accept();
		});
	reload();
}

QString ui::ColorsDialog::hex() const
{
	return m_result;
}

void ui::ColorsDialog::reload()
{
	m_list->clear();

	for (const QString& hex : m_storage->colors())
	{
		new QListWidgetItem(colorIcon(hex), hex, m_list);
	}
	setError(m_error, QString());
}

bool ui::ColorsDialog::readHex(QString& hex)
{
	hex = m_input->text().trimmed().remove('#').toUpper();
	quint32 c;

	if (!hexToColor(hex, c))
	{
		setError(m_error, Lang::getText("INVALID_HEX"));
		return false;
	}
	return true;
}

void ui::ColorsDialog::addColor()
{
	QString hex;

	if (!readHex(hex))
	{
		return;
	}
	auto list = m_storage->colors();

	if (list.contains(hex, Qt::CaseInsensitive))
	{
		setError(m_error, Lang::getText("COLOR_EXISTS"));
		return;
	}
	list << hex;
	m_storage->setColors(list);
	reload();
}

void ui::ColorsDialog::removeColor()
{
	const auto* item = m_list->currentItem();

	if (!item)
	{
		return;
	}
	auto list = m_storage->colors();
	list.removeAll(item->text());
	m_storage->setColors(list);
	reload();
}

void ui::ColorsDialog::applyColor()
{
	QString hex;

	if (!readHex(hex))
	{
		return;
	}
	m_result = hex;
	accept();
}
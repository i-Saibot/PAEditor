#pragma once

#include <QLineEdit>
#include <QPlainTextEdit>
#include <QStyle>


namespace ui
{

class LineEdit : public QLineEdit
{
public:
	explicit LineEdit(QWidget* parent = nullptr) : QLineEdit(parent)
	{
		setProperty("empty", true);

		connect(this, &QLineEdit::textChanged, this, [this](const QString& text)
			{
				setProperty("empty", text.isEmpty());
				style()->unpolish(this);
				style()->polish(this);
			});
	}
};

class PlainTextEdit : public QPlainTextEdit
{
public:
	explicit PlainTextEdit(QWidget* parent = nullptr) : QPlainTextEdit(parent)
	{
		setProperty("empty", true);

		connect(this, &QPlainTextEdit::textChanged, this, [this]
			{
				setProperty("empty", document()->isEmpty());
				style()->unpolish(this);
				style()->polish(this);
			});
	}
};

}
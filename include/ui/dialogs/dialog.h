#pragma once

#include <QDialog>

class QHBoxLayout;
class QVBoxLayout;
class QPushButton;

namespace ui
{

class Dialog : public QDialog
{
	Q_OBJECT

public:
	enum class Button
	{
		Accept,
		Reject,
		Danger,
		Normal
	};
	explicit Dialog(const QString& title, QWidget* parent = nullptr);

	QVBoxLayout* content() const;
	QPushButton* addButton(const QString& text, Button kind);

protected:
	void showEvent(QShowEvent* event) override;

private:
	QVBoxLayout* m_content = nullptr;
	QHBoxLayout* m_left = nullptr;
	QHBoxLayout* m_right = nullptr;
};

void info(
	QWidget* parent,
	const QString& title,
	const QString& text,
	const QString& button1,
	const QString& button2 = {}
);
void error(
	QWidget* parent,
	const QString& title,
	const QString& text,
	const QString& button1,
	const QString& button2 = {}
);
bool ask(
	QWidget* parent,
	const QString& title,
	const QString& text,
	const QString& yes,
	const QString& no
);
int list(
	QWidget* parent,
	const QString& title,
	const QStringList& items,
	const QString& button1,
	const QString& button2 = {},
	int current = 0
);

}
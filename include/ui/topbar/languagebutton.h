#pragma once

#include <QWidget>


class QLabel;
class QMenu;

namespace ui
{

class LanguageButton : public QWidget
{
	Q_OBJECT

public:
	explicit LanguageButton(QWidget* parent = nullptr);
	void setCurrent(const QString& name, const QString& file);

signals:
	void languageSelected(const QString& file);

private:
	QLabel* m_text = nullptr;
	QMenu* m_menu = nullptr;
};

}
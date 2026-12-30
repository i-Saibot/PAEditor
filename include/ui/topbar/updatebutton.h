#pragma once

#include <QWidget>


class QToolButton;

namespace ui
{

class UpdateButton : public QWidget
{
	Q_OBJECT

public:
	explicit UpdateButton(QWidget* parent = nullptr);
	void setVersion(const QString& version);
	void setUpdateAvailable(bool available);

signals:
	void updateRequested();

private:
	QToolButton* m_button = nullptr;
};

}
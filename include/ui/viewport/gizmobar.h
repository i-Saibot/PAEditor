#pragma once

#include <QWidget>

#include <array>


class QToolButton;

namespace ui
{

class GizmoBar : public QWidget
{
	Q_OBJECT

public:
	explicit GizmoBar(QWidget* parent);

	void setState(bool editing, int mode);

signals:
	void editClicked();
	void modeClicked(int mode);
	void applyClicked();
	void cancelClicked();

private:
	QWidget* makeModes();
	QWidget* makeActions();

	std::array<QToolButton*, 3> m_modeButtons{};
	QToolButton* m_edit = nullptr;
	QWidget* m_modes = nullptr;
	QWidget* m_actions = nullptr;
};

}
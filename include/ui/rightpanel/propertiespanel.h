#pragma once

#include "ui/rightpanel/panelwidgets.h"
#include "attach/attachments.h"

#include <QWidget>


class QLabel;
class QSpinBox;
class QComboBox;

namespace ui
{

class PropertiesPanel : public QWidget
{
	Q_OBJECT

public:
	explicit PropertiesPanel(QWidget* parent = nullptr);

	void setSlot(int index, const AttachSlot& slot, int targetCount);
	void setModelError(const QString& error);

signals:
	void edited(const AttachSlot& before, const AttachSlot& after);
	void objectsRequested();
	void colorRequested(int which);
	void colorListRequested(int which);

private:
	QLabel* m_header = nullptr;
	QLabel* m_multi = nullptr;
	QWidget* m_content = nullptr;
	QSpinBox* m_model = nullptr;
	QComboBox* m_bone = nullptr;
	QLabel* m_error = nullptr;

	panel_widgets::ValueFields m_offset{};
	panel_widgets::ValueFields m_rotation{};
	panel_widgets::ValueFields m_scale{};
	panel_widgets::ColorButtons m_colors{};

	AttachSlot m_slot;
	bool m_updating = false;

	void setColorButton(QToolButton* button, quint32 argb);
	void emitEdit();
};

}
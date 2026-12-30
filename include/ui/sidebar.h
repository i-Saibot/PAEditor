#pragma once

#include "ui/viewport/viewport.h"

#include <QWidget>


namespace ui
{

class SideBar : public QWidget
{
	Q_OBJECT

public:
	explicit SideBar(QWidget* parent = nullptr);

signals:
	void showBonesToggled(bool visible);
	void showGridToggled(bool visible);
	void viewRequested(ui::Viewport::ViewPreset view);
	void cameraRequested();
};

}
#pragma once

#include <QWidget>


class QSpinBox;

namespace ui
{

class SkinSelector : public QWidget
{
	Q_OBJECT

public:
	explicit SkinSelector(QWidget* parent = nullptr);
	void setSkin(int id);

signals:
	void chooseSkinRequested();
	void stepSkinRequested(int dir, bool exportAfter);
	void applySkinRequested(int id, bool record);

private:
	QSpinBox* m_skinSpin = nullptr;
};

}
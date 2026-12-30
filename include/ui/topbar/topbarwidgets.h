#pragma once

#include "ui/icons.h"

#include <QString>


class QWidget;
class QHBoxLayout;
class QToolButton;
class QLabel;
class QMenu;


namespace ui::topbar_widgets
{

QWidget* makeGroup(QWidget* parent, QHBoxLayout*& layout);
QToolButton* makeGroupButton(const QString& text, QWidget* parent);
QToolButton* makeMenuButton(Icons::Kind icon, const QString& text, QWidget* parent, QLabel** textLabel = nullptr);

}
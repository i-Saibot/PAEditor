#pragma once

#include <QColor>
#include <QIcon>


namespace ui::Icons
{

enum class Kind
{
	ChevronDown,
	ChevronRight,
	ChevronLeft,
	Undo,
	Redo,
	Play,
	Pause,
	NavLeft,
	NavRight,
	Bones,
	Floor,
	ViewCube,
	Camera,
	Folder,
	Export,
	Globe,
	List,
	Edit,
	Move,
	Rotate,
	Scale,
	Check,
	Cross,
	Plus
};

QIcon make(Kind kind, const QColor& color = QColor(0xD6, 0xD6, 0xD6), int size = 16);

}
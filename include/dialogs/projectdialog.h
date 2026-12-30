#pragma once

#include "ui/dialogs/projectdialog.h"


class PaeStorage;

namespace dialogs
{

struct ProjectChoice
{
	QString name;
	bool create = false;
	bool rootChanged = false;
};

ProjectChoice selectProject(PaeStorage& storage, ui::ProjectDialog::Mode mode, QWidget* parent);

}
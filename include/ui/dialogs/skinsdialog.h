#pragma once

#include "ui/dialogs/dialog.h"

#include <functional>


class PreviewRenderer;

namespace ui
{

class SkinsDialog : public Dialog
{
	Q_OBJECT

public:
	SkinsDialog(PreviewRenderer* previews, int current, std::function<void(int)> apply, QWidget* parent = nullptr);
	~SkinsDialog() override;

private:
	PreviewRenderer* m_previews = nullptr;
};

}
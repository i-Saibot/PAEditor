#pragma once

#include "ui/dialogs/dialog.h"
#include "constants.h"


class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QVBoxLayout;
class PaeStorage;

namespace ui
{

class AnimationsDialog : public Dialog
{
	Q_OBJECT

public:
	AnimationsDialog(PaeStorage* storage, int current, QWidget* parent = nullptr);
	int animation() const;

private:
	QVBoxLayout* makeFavoritesColumn();
	QVBoxLayout* makeAllColumn();
	void fillAll(int current);
	void choose(const QListWidgetItem* item);
	void reloadFavorites();
	void filterAll(const QString& text);
	void addFavorite();
	void removeFavorite();

	PaeStorage* m_storage = nullptr;
	QListWidget* m_favorites = nullptr;
	QListWidget* m_all = nullptr;
	QLineEdit* m_search = nullptr;
	QLineEdit* m_favName = nullptr;
	QLabel* m_error = nullptr;
	int m_result = constants::INVALID_ANIMATION_ID;
};

}
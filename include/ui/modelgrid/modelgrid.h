#pragma once

#include "previews/previews.h"

#include <QList>
#include <QWidget>


class QLabel;
class QLineEdit;
class QListView;
class QTimer;

namespace ui
{

class ModelGridModel;
class TileDelegate;

class ModelGrid : public QWidget
{
	Q_OBJECT

public:
	ModelGrid(PreviewRenderer* previews, PreviewRenderer::Kind kind, QWidget* parent = nullptr);

	void setIds(const QList<int>& ids);
	int count() const;
	bool contains(int id) const;
	int currentId() const;
	void setCurrentId(int id);

signals:
	void idClicked(int id);
	void idActivated(int id);

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	void makeView(PreviewRenderer* previews);
	void updateEmpty();
	void updateTileSize();

	PreviewRenderer::Kind m_kind;
	TileDelegate* m_delegate = nullptr;
	ModelGridModel* m_model = nullptr;
	QTimer* m_scrollTimer = nullptr;
	QLineEdit* m_search = nullptr;
	QListView* m_view = nullptr;
	QLabel* m_empty = nullptr;
	QList<int> m_ids;
};

}
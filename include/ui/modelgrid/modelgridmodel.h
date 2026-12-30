#pragma once

#include "previews/previews.h"

#include <QAbstractListModel>


namespace ui
{

class ModelGridModel : public QAbstractListModel
{
	Q_OBJECT

public:
	ModelGridModel(PreviewRenderer* previews, PreviewRenderer::Kind kind, QObject* parent = nullptr);

	void setIds(const QList<int>& ids);
	void setFilter(const QString& text);

	int idAt(int row) const;
	int rowOf(int id) const;

	int rowCount(const QModelIndex& parent = QModelIndex()) const override;
	QVariant data(const QModelIndex& index, int role) const override;

private:
	void rebuild();

	PreviewRenderer* m_previews = nullptr;
	PreviewRenderer::Kind m_kind;
	QList<int> m_all;
	QList<int> m_visible;
	QHash<int, int> m_rows;
	QHash<int, QString> m_names;
	QString m_filter;
};

}
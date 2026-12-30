#include "ui/modelgrid/modelgridmodel.h"
#include "ui/modelgrid/modelgridconstants.h"


ui::ModelGridModel::ModelGridModel(PreviewRenderer* previews, PreviewRenderer::Kind kind, QObject* parent)
	: QAbstractListModel(parent), m_previews(previews), m_kind(kind)
{
}

void ui::ModelGridModel::setIds(const QList<int>& ids)
{
	m_all = ids;
	m_names.clear();

	for (int id : ids)
	{
		m_names.insert(id, m_previews->modelName(m_kind, id));
	}
	rebuild();
}

void ui::ModelGridModel::setFilter(const QString& text)
{
	m_filter = text.trimmed();
	rebuild();
}

int ui::ModelGridModel::idAt(int row) const
{
	return row >= 0 && row < m_visible.size() ? m_visible[row] : -1;
}

int ui::ModelGridModel::rowOf(int id) const
{
	return m_rows.value(id, -1);
}

int ui::ModelGridModel::rowCount(const QModelIndex& parent) const
{
	return parent.isValid() ? 0 : m_visible.size();
}

QVariant ui::ModelGridModel::data(const QModelIndex& index, int role) const
{
	if (!index.isValid() || index.row() >= m_visible.size())
	{
		return {};
	}
	const int id = m_visible[index.row()];

	switch (role)
	{
		case Qt::UserRole:
		{
			return id;
		}
		case modelgrid::NAME_ROLE:
		{
			return m_names.value(id);
		}
		case Qt::ToolTipRole:
		{
			return QStringLiteral("%1 — %2").arg(id).arg(m_names.value(id));
		}
		default: return {};
	}
}

void ui::ModelGridModel::rebuild()
{
	beginResetModel();
	m_visible.clear();
	m_rows.clear();

	for (int id : std::as_const(m_all))
	{
		if (!m_filter.isEmpty() && !QString::number(id).contains(m_filter)
			&& !m_names.value(id).contains(m_filter, Qt::CaseInsensitive))
		{
			continue;
		}
		m_rows.insert(id, m_visible.size());
		m_visible << id;
	}
	endResetModel();
}
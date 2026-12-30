#pragma once

#include <QWidget>
#include <functional>


class QLabel;
class QPushButton;
struct AttachProject;

namespace ui
{

class AttachTree;

class AttachList : public QWidget
{
	Q_OBJECT

public:
	explicit AttachList(QWidget* parent = nullptr);

	QList<int> selection() const;

	void setProject(
		const AttachProject& project,
		int current,
		const QList<int>& selection,
		const std::function<QString(int)>& modelName
	);
signals:
	void noteRequested();
	void duplicateRequested();
	void symmetryRequested();
	void deleteRequested();
	void addRequested();
	void deleteAllRequested();
	void selectionChanged(const QList<int>& slots, int current);

private:
	QLabel* m_labelCount = nullptr;
	AttachTree* m_tree = nullptr;
	QPushButton* m_deleteAll = nullptr;
};

}
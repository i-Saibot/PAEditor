#pragma once

#include <QTreeWidget>
#include <functional>


class QPushButton;
class AttachProject;

namespace ui
{

class AttachTree : public QTreeWidget
{
	Q_OBJECT

public:
	explicit AttachTree(QWidget* parent = nullptr);

	QList<int> selectedSlots() const;

	void setProject(
		const AttachProject& project,
		int current,
		const QList<int>& selection,
		const std::function<QString(int)>& modelName
	);
protected:
	bool eventFilter(QObject* watched, QEvent* event) override;
	void keyPressEvent(QKeyEvent* event) override;

signals:
	void noteRequested();
	void duplicateRequested();
	void symmetryRequested();
	void deleteRequested();
	void addRequested();
	void slotsSelectionChanged(const QList<int>& slots, int current);

private:
	QPushButton* m_addAttach = nullptr;

	void setupConnections();
	void showContextMenu(const QPoint& pos);
	void placeAddButton();
};

}
#pragma once

#include "ui/dialogs/dialog.h"

#include <QList>


class QLabel;
class QLineEdit;
class QListWidget;

namespace ui
{

struct ProjectItem
{
	QString name;
	QString details;
	bool exists = false;
};

class ProjectDialog : public Dialog
{
	Q_OBJECT

public:
	enum Mode { Open, Create, Start };

	ProjectDialog(Mode mode, QWidget* parent = nullptr);

	void setRoot(const QString& path);
	void setProjects(const QList<ProjectItem>& projects);
	void showError(const QString& text);

signals:
	void createRequested(const QString& name);
	void openRequested(const QString& name);
	void removeRequested(const QString& name);
	void rootRequested();

private:
	QWidget* makeCreatePage(Mode mode);
	QWidget* makeOpenPage();
	void openCurrent();

	QLabel* m_rootLabel = nullptr;
	QLineEdit* m_search = nullptr;
	QListWidget* m_list = nullptr;
	QLineEdit* m_name = nullptr;
	QLabel* m_error = nullptr;
};

}
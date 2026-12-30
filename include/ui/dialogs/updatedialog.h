#pragma once

#include "ui/dialogs/dialog.h"
#include "updater.h"


class QLabel;
class QProgressBar;
class QPushButton;

namespace ui
{

class UpdateDialog : public Dialog
{
	Q_OBJECT

public:
	UpdateDialog(Updater* updater, const ReleaseInfo& release, QWidget* parent = nullptr);
	~UpdateDialog() override;

	static void watch(Updater* updater, QWidget* window);

private:
	QWidget* makeNotes(const QString& notes);
	void startUpdate();
	void showProgress(qint64 received, qint64 total);
	void showFailure(const QString& error);
	void setBusy(bool busy);

	Updater* m_updater = nullptr;
	ReleaseInfo m_release;
	QProgressBar* m_progress = nullptr;
	QLabel* m_status = nullptr;
	QPushButton* m_update = nullptr;
	QPushButton* m_later = nullptr;
};

}
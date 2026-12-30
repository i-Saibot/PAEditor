#include "ui/dialogs/updatedialog.h"
#include "ui/dialogs/dialogutils.h"
#include "languages.h"
#include "constants.h"

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QTextBrowser>
#include <QVBoxLayout>


namespace
{

QString prepareNotes(const QString& notes)
{
	static const QRegularExpression mdImage(QStringLiteral("!\\[([^\\]]*)\\]\\(([^)\\s]+)[^)]*\\)"));
	static const QRegularExpression htmlImage(QStringLiteral("<img[^>]*>"), QRegularExpression::CaseInsensitiveOption);

	QString cleaned = notes;
	cleaned.remove(mdImage);
	cleaned.remove(htmlImage);

	cleaned += QStringLiteral("\n\n---\n\n[%1](%2)\n")
		.arg(Lang::getText("UPDATE_RELEASE_PAGE"),
		QString(constants::LATEST_RELEASE_URL)
	);
	return cleaned;
}

}

ui::UpdateDialog::UpdateDialog(Updater* updater, const ReleaseInfo& release, QWidget* parent)
	: Dialog(Lang::getText("UPDATE_TITLE"), parent), m_updater(updater), m_release(release)
{
	setMinimumSize(620, 560);

	auto* title = makeLabel(Lang::getText("UPDATE_AVAILABLE").arg(release.version), "Section", this);
	title->setWordWrap(true);
	content()->addWidget(title);

	if (!release.notes.trimmed().isEmpty())
	{
		content()->addWidget(makeNotes(release.notes), 1);
	}
	if (release.asset.isEmpty())
	{
		auto* hint = makeLabel(Lang::getText("UPDATE_MANUAL_ONLY"), "Muted", this);
		hint->setWordWrap(true);
		content()->addWidget(hint);
	}
	m_progress = new QProgressBar(this);
	m_progress->setTextVisible(true);
	m_progress->hide();
	content()->addWidget(m_progress);

	m_status = makeErrorLabel(this);
	content()->addWidget(m_status);
	content()->addWidget(makeSeparator(this));

	auto* row = new QHBoxLayout;
	row->setSpacing(8);
	row->addStretch();

	m_update = makeButton("UPDATE", "Accent", this);
	row->addWidget(m_update);

	m_later = makeButton("LATER", "", this);
	row->addWidget(m_later);
	content()->addLayout(row);

	connect(m_update, &QPushButton::clicked, this, &UpdateDialog::startUpdate);
	connect(m_later, &QPushButton::clicked, this, &QDialog::reject);
	connect(updater, &Updater::downloadProgress, this, &UpdateDialog::showProgress);
	connect(updater, &Updater::installFailed, this, &UpdateDialog::showFailure);
	connect(updater, &Updater::installed, this, [this]
		{
			accept();
			Updater::restart();
		});
}

ui::UpdateDialog::~UpdateDialog()
{
	m_updater->cancelInstall();
}

void ui::UpdateDialog::watch(Updater* updater, QWidget* window)
{
	connect(updater, &Updater::updateFound, window, [updater, window](const ReleaseInfo& release)
		{
			UpdateDialog(updater, release, window).exec();
		});
	connect(updater, &Updater::upToDate, window, [window](bool manual)
		{
			if (manual)
			{
				ui::info(window, Lang::getText("UPDATE_TITLE"), Lang::getText("UPDATE_LATEST").arg(Updater::currentVersion()), QStringLiteral("OK"));
			}
		});
	connect(updater, &Updater::checkFailed, window, [window](const QString& error, bool manual)
		{
			if (manual)
			{
				ui::error(window, Lang::getText("UPDATE_TITLE"), Lang::getText("UPDATE_CHECK_FAILED").arg(error), QStringLiteral("OK"));
			}
		});
}

QWidget* ui::UpdateDialog::makeNotes(const QString& notes)
{
	auto* text = new QTextBrowser(this);
	text->setMarkdown(prepareNotes(notes));
	text->setOpenExternalLinks(true);
	text->setMinimumHeight(360);
	return text;
}

void ui::UpdateDialog::startUpdate()
{
	if (m_release.asset.isEmpty())
	{
		QDesktopServices::openUrl(m_release.page);
		accept();
		return;
	}
	setBusy(true);
	setError(m_status, QString());
	m_progress->setRange(0, 0);
	m_progress->show();
	m_updater->install(m_release.asset);
}

void ui::UpdateDialog::showProgress(qint64 received, qint64 total)
{
	if (total > 0)
	{
		m_progress->setRange(0, 100);
		m_progress->setValue(int(received * 100 / total));
	}
}

void ui::UpdateDialog::showFailure(const QString& error)
{
	m_progress->hide();
	setError(m_status, Lang::getText("UPDATE_FAILED").arg(error));
	setBusy(false);
}

void ui::UpdateDialog::setBusy(bool busy)
{
	m_update->setEnabled(!busy);
	m_later->setEnabled(!busy);
}
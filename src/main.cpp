#include "mainwindow.h"
#include "crashhandler.h"
#include "version.h"
#include "languages.h"
#include "constants.h"
#include "ui/dialogs/dialog.h"
#include "ui/style.h"
#include "ui/splash.h"

#include <QApplication>
#include <QSurfaceFormat>
#include <QDir>
#include <QFile>
#include <QSettings>


namespace
{

bool loadLanguage()
{
	QSettings settings;
	const QString langFile = settings.value(QStringLiteral("language")).toString();

	if (!langFile.isEmpty() && Lang::load(langFile))
	{
		return true;
	}
	QStringList list;
	const QList<Lang::LanguageInfo> langs = Lang::findLanguages();

	for (const Lang::LanguageInfo& info : langs)
	{
		list.append(info.name);
	}
	const int index = ui::list(
		nullptr,
		QStringLiteral("Languages"),
		list,
		QStringLiteral("»"),
		QStringLiteral("X")
	);
	if (index == constants::DIALOG_LIST_CLOSED)
	{
		return false;
	}
	Lang::load(langs[index].file);
	settings.setValue(QStringLiteral("language"), langs[index].file);
	return true;
}

}

int main(int argc, char* argv[])
{
	QSurfaceFormat fmt;
	fmt.setVersion(3, 3);
	fmt.setProfile(QSurfaceFormat::CoreProfile);
	fmt.setDepthBufferSize(24);
	QSurfaceFormat::setDefaultFormat(fmt);

	QApplication app(argc, argv);
	QApplication::setApplicationName(QStringLiteral(APP_NAME));
	QApplication::setOrganizationName(QStringLiteral(APP_ORGANIZATION));
	QApplication::setApplicationVersion(QStringLiteral(APP_VERSION));

	crash_handler::install();
	ui::style::applyTheme(app);
	ui::style::applyStyles(app);

	if (!loadLanguage())
	{
		return 0;
	}
	ui::Splash splash;
	splash.show();
	ui::Splash::step(QString(), 0);

	MainWindow w;
	ui::Splash::step(Lang::getText("LOAD_DONE"), 100);
	w.showMaximized();
	splash.finish(&w);

	const QString crash = crash_handler::consumeLastCrash();

	if (!crash.isEmpty())
	{
		ui::info(
			&w,
			Lang::getText("CRASH_TITLE"),
			Lang::getText("CRASH_REPORT").arg(QDir::toNativeSeparators(crash)),
			QStringLiteral("»")
		);
	}
	return app.exec();
}
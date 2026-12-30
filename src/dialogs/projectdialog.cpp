#include "dialogs/projectdialog.h"
#include "storage/paestorage.h"
#include "languages.h"

#include <QDateTime>
#include <QFileDialog>
#include <QFileInfo>


namespace
{

QList<ui::ProjectItem> loadItems(PaeStorage& storage)
{
	QList<ui::ProjectItem> items;
	const QStringList names = storage.projects();

	for (const QString& name : names)
	{
		ui::ProjectItem item
		{
			name, Lang::getText("PROJECT_FILE_NOT_FOUND"),
			storage.projectExists(name)
		};
		if (item.exists)
		{
			AttachProject p;
			storage.loadProject(name, p, nullptr);
			const QDateTime modified = QFileInfo(storage.projectFile(name)).lastModified();

			item.details = Lang::getText("PROJECT_DETAILS")
				.arg(p.usedCount())
				.arg(p.skin)
				.arg(modified.toString(QStringLiteral("dd.MM.yyyy HH:mm")));
		}
		items.append(item);
	}
	return items;
}

}

dialogs::ProjectChoice dialogs::selectProject(PaeStorage& storage, ui::ProjectDialog::Mode mode, QWidget* parent)
{
	ui::ProjectDialog dlg(mode, parent);
	ProjectChoice choice;

	const auto reload = [&]
		{
			dlg.setRoot(storage.root());
			dlg.setProjects(loadItems(storage));
		};
	QObject::connect(&dlg, &ui::ProjectDialog::createRequested, &dlg, [&](const QString& name)
		{
			QString err;

			if (!PaeStorage::isValidProjectName(name, &err))
			{
				dlg.showError(err);
				return;
			}
			if (storage.projectExists(name))
			{
				dlg.showError(Lang::getText("PROJECT_EXISTS"));
				return;
			}
			choice.name = name;
			choice.create = true;
			dlg.accept();
		});
	QObject::connect(&dlg, &ui::ProjectDialog::openRequested, &dlg, [&](const QString& name)
		{
			if (!storage.projectExists(name))
			{
				dlg.showError(Lang::getText("PROJECT_FILE_WITH_NAME_NOT_FOUND"));
				return;
			}
			choice.name = name;
			dlg.accept();
		});
	QObject::connect(&dlg, &ui::ProjectDialog::removeRequested, &dlg, [&](const QString& name)
		{
			const bool yes = ui::ask(
				&dlg,
				dlg.windowTitle(),
				Lang::getText("ASK_REMOVE_PROJECT_FROM_LIST").arg(name),
				Lang::getText("YES"),
				Lang::getText("NO"));

			if (yes)
			{
				storage.removeFromList(name);
				reload();
			}
		});
	QObject::connect(&dlg, &ui::ProjectDialog::rootRequested, &dlg, [&]
		{
			const QString dir = QFileDialog::getExistingDirectory(&dlg, Lang::getText("DATA_FOLDER"), storage.root());

			if (dir.isEmpty())
			{
				return;
			}
			storage.setRoot(dir);
			choice.rootChanged = true;
			reload();
		});
	reload();
	dlg.exec();

	return choice;
}
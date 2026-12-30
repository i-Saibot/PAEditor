#include "updater.h"
#include "languages.h"
#include "constants.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QSaveFile>
#include <QVersionNumber>



namespace
{

constexpr QLatin1StringView UPDATE_ASSET("PAEditor-update.zip");

constexpr int UNPACK_START_TIMEOUT_MS = 5'000;
constexpr int UNPACK_TIMEOUT_MS = 120'000;
constexpr qint64 COMPARE_CHUNK_SIZE = 1 << 20;

QString appPath(const char* name)
{
	return QDir(QCoreApplication::applicationDirPath()).filePath(QLatin1String(name));
}

QNetworkRequest makeRequest(const QUrl& url)
{
	QNetworkRequest request(url);
	request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("PAEditor/%1").arg(Updater::currentVersion()));
	request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
	return request;
}

QVersionNumber parseVersion(QString tag)
{
	if (tag.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
	{
		tag.remove(0, 1);
	}
	return QVersionNumber::fromString(tag);
}

QUrl findAsset(const QJsonArray& assets)
{
	for (const QJsonValue& v : assets)
	{
		const QJsonObject a = v.toObject();

		if (a.value(QLatin1String("name")).toString().compare(UPDATE_ASSET, Qt::CaseInsensitive) == 0)
		{
			return QUrl(a.value(QStringLiteral("browser_download_url")).toString());
		}
	}
	return {};
}

bool sameContent(const QString& first, const QString& second)
{
	QFile a(first);
	QFile b(second);

	if (!a.open(QIODevice::ReadOnly) || !b.open(QIODevice::ReadOnly) || a.size() != b.size())
	{
		return false;
	}
	while (!a.atEnd())
	{
		if (a.read(COMPARE_CHUNK_SIZE) != b.read(COMPARE_CHUNK_SIZE))
		{
			return false;
		}
	}
	return true;
}

}

Updater::Updater(QObject* parent) : QObject(parent), m_network(new QNetworkAccessManager(this))
{
}

QString Updater::currentVersion()
{
	return QStringLiteral(PAE_VERSION);
}

void Updater::cleanupOldExecutable()
{
	QFile::remove(QCoreApplication::applicationFilePath() + QStringLiteral(".old"));
	QDir(appPath("update_staging")).removeRecursively();
	QFile::remove(appPath("update_download.zip"));
}

void Updater::restart()
{
	QProcess::startDetached(QCoreApplication::applicationFilePath(), {});
	QCoreApplication::quit();
}

void Updater::check(bool manual)
{
	if (m_busy)
	{
		return;
	}
	m_busy = true;
	auto* reply = m_network->get(makeRequest(QUrl(QString(constants::RELEASE_API))));

	connect(reply, &QNetworkReply::finished, this, [this, reply, manual]
		{
			reply->deleteLater();
			onReleaseReply(reply, manual);
			m_busy = false;
		});
}

void Updater::onReleaseReply(QNetworkReply* reply, bool manual)
{
	if (reply->error() != QNetworkReply::NoError)
	{
		emit checkFailed(reply->errorString(), manual);
		return;
	}
	const QJsonObject release = QJsonDocument::fromJson(reply->readAll()).object();
	const QVersionNumber latest = parseVersion(release.value(QStringLiteral("tag_name")).toString());

	if (latest.isNull() || latest <= QVersionNumber::fromString(currentVersion()))
	{
		emit upToDate(manual);
		return;
	}
	ReleaseInfo info;
	info.version = latest.toString();
	info.notes = release.value(QStringLiteral("body")).toString();
	info.asset = findAsset(release.value(QStringLiteral("assets")).toArray());
	info.page = QUrl(release.value(QStringLiteral("html_url")).toString());
	emit updateFound(info);
}

void Updater::install(const QUrl& asset)
{
	if (m_download)
	{
		return;
	}
	const QString target = appPath("update_download.zip");
	auto* file = new QSaveFile(target);

	if (!file->open(QIODevice::WriteOnly))
	{
		const QString error = file->errorString();
		delete file;
		emit installFailed(error);
		return;
	}
	auto* reply = m_network->get(makeRequest(asset));
	m_download = reply;
	file->setParent(reply);

	connect(reply, &QNetworkReply::readyRead, this, [reply, file] { file->write(reply->readAll()); });
	connect(reply, &QNetworkReply::downloadProgress, this, &Updater::downloadProgress);

	connect(reply, &QNetworkReply::finished, this, [this, reply, file, target]
		{
			m_download = nullptr;
			reply->deleteLater();

			QString error;

			if (reply->error() != QNetworkReply::NoError)
			{
				error = reply->errorString();
				file->cancelWriting();
			}
			else
			{
				file->write(reply->readAll());

				if (!file->commit())
				{
					error = file->errorString();
				}
				else
				{
					applyUpdateZip(target, &error);
				}
				QFile::remove(target);
			}
			if (error.isEmpty())
			{
				emit installed();
			}
			else
			{
				emit installFailed(error);
			}
		});
}

void Updater::cancelInstall()
{
	if (!m_download)
	{
		return;
	}
	m_download->disconnect(this);
	m_download->abort();
	m_download->deleteLater();
	m_download = nullptr;
}

bool Updater::applyUpdateZip(const QString& zipPath, QString* error)
{
	const QString staging = appPath("update_staging");
	QDir(staging).removeRecursively();
	QDir().mkpath(staging);
	QProcess tar;

	tar.start(QStringLiteral("tar"), { QStringLiteral("-xf"), zipPath, QStringLiteral("-C"), staging });

	if (!tar.waitForStarted(UNPACK_START_TIMEOUT_MS) || !tar.waitForFinished(UNPACK_TIMEOUT_MS) || tar.exitCode() != 0)
	{
		QDir(staging).removeRecursively();
		*error = Lang::getText("UPDATE_UNPACK_FAILED");
		return false;
	}
	const QDir appDir(QCoreApplication::applicationDirPath());
	const QString exe = QCoreApplication::applicationFilePath();
	const QString oldExe = exe + QStringLiteral(".old");
	bool exeReplaced = false;

	QDirIterator it(staging, QDir::Files, QDirIterator::Subdirectories);

	while (it.hasNext())
	{
		const QString src = it.next();
		const QString rel = QDir(staging).relativeFilePath(src);
		const QString dst = appDir.filePath(rel);

		if (sameContent(src, dst))
		{
			continue;
		}
		if (QFileInfo(dst) == QFileInfo(exe))
		{
			QFile::remove(oldExe);

			if (!QFile::rename(exe, oldExe))
			{
				*error = Lang::getText("UPDATE_RENAME_FAILED");
				QDir(staging).removeRecursively();
				return false;
			}
			exeReplaced = true;
		}
		else
		{
			QDir().mkpath(QFileInfo(dst).absolutePath());

			if (QFile::exists(dst))
			{
				QFile::setPermissions(dst, QFile::permissions(dst) | QFileDevice::WriteOwner | QFileDevice::WriteUser);
				QFile::remove(dst);
			}
		}
		QFile source(src);

		if (!source.copy(dst))
		{
			if (exeReplaced)
			{
				QFile::rename(oldExe, exe);
			}
			*error = Lang::getText("UPDATE_FAILED").arg(QStringLiteral("%1 (%2)").arg(rel, source.errorString()));
			QDir(staging).removeRecursively();
			return false;
		}
	}
	QDir(staging).removeRecursively();
	return true;
}
#pragma once

#include <QObject>
#include <QString>
#include <QUrl>


class QNetworkAccessManager;
class QNetworkReply;

struct ReleaseInfo
{
	QString version;
	QString notes;
	QUrl asset;
	QUrl page;
};

class Updater : public QObject
{
	Q_OBJECT

public:
	explicit Updater(QObject* parent = nullptr);

	static QString currentVersion();
	static void cleanupOldExecutable();
	static void restart();

	void check(bool manual);
	void install(const QUrl& asset);
	void cancelInstall();

signals:
	void updateFound(const ReleaseInfo& release);
	void upToDate(bool manual);
	void checkFailed(const QString& error, bool manual);
	void downloadProgress(qint64 received, qint64 total);
	void installed();
	void installFailed(const QString& error);

private:
	void onReleaseReply(QNetworkReply* reply, bool manual);
	bool applyUpdateZip(const QString& zipPath, QString* error);

	QNetworkAccessManager* m_network = nullptr;
	QNetworkReply* m_download = nullptr;
	bool m_busy = false;
};
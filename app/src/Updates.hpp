// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

class QNetworkAccessManager;

// Looks once a day on GitHub for a newer MultiBroadcast release. It only
// tells you; nothing is downloaded or installed by itself.
class UpdateChecker : public QObject {
	Q_OBJECT
public:
	static UpdateChecker &get();
	void start();
	void stop();
	void checkNow();

	bool hasUpdate() const { return !newVersion.isEmpty(); }
	QString version() const { return newVersion; }
	QString pageUrl() const { return url; }

	static bool enabled();
	// True if version a is newer than b ("1.2.0" > "1.2.0-dev.4" > "1.1.9").
	static bool isNewer(const QString &a, const QString &b);

signals:
	void updateAvailable(const QString &version, const QString &url);

private:
	UpdateChecker() = default;
	void maybeCheck();
	QNetworkAccessManager *net = nullptr;
	QTimer timer;
	QString newVersion, url;
};

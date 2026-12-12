// SPDX-License-Identifier: GPL-2.0-or-later
#include "Updates.hpp"
#include "AppSettings.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>

#include <obs.h>

namespace {
const char *kLatest = "https://api.github.com/repos/linviteur/MultiBroadcast/releases/latest";

struct Ver {
	int part[3] = {0, 0, 0};
	bool pre = false; // "-dev.4", "-beta"...
	int preNum = 0;
	bool ok = false;
};

Ver parse(QString s)
{
	Ver v;
	s = s.trimmed();
	if (s.startsWith(QLatin1Char('v')) || s.startsWith(QLatin1Char('V')))
		s.remove(0, 1);
	static const QRegularExpression re(QStringLiteral("^(\\d+)\\.(\\d+)\\.(\\d+)(?:-[A-Za-z]*\\.?(\\d+)?)?"));
	const auto m = re.match(s);
	if (!m.hasMatch())
		return v;
	for (int i = 0; i < 3; ++i)
		v.part[i] = m.captured(i + 1).toInt();
	v.pre = s.contains(QLatin1Char('-'));
	v.preNum = m.captured(4).toInt();
	v.ok = true;
	return v;
}
} // namespace

UpdateChecker &UpdateChecker::get()
{
	static UpdateChecker u;
	return u;
}

bool UpdateChecker::enabled()
{
	return AppSettings::ini().value("update/check", true).toBool();
}

bool UpdateChecker::isNewer(const QString &a, const QString &b)
{
	const Ver x = parse(a), y = parse(b);
	if (!x.ok || !y.ok)
		return false;
	for (int i = 0; i < 3; ++i)
		if (x.part[i] != y.part[i])
			return x.part[i] > y.part[i];
	if (x.pre != y.pre)
		return !x.pre; // a release beats its own previews
	return x.pre && x.preNum > y.preNum;
}

void UpdateChecker::start()
{
	if (!net)
		net = new QNetworkAccessManager(this);
	timer.setInterval(60 * 60 * 1000); // look every hour whether a day has passed
	connect(&timer, &QTimer::timeout, this, &UpdateChecker::maybeCheck, Qt::UniqueConnection);
	timer.start();
	QTimer::singleShot(15000, this, &UpdateChecker::maybeCheck);
}

void UpdateChecker::stop()
{
	timer.stop();
	delete net;
	net = nullptr;
}

void UpdateChecker::maybeCheck()
{
	if (!enabled())
		return;
	const qint64 last = AppSettings::ini().value("update/last_check", 0).toLongLong();
	const qint64 now = QDateTime::currentSecsSinceEpoch();
	// Once a day; but always once per start if a newer version was seen before.
	if (now - last < 24 * 3600 && AppSettings::ini().value("update/seen", QString()).toString().isEmpty())
		return;
	checkNow();
}

void UpdateChecker::checkNow()
{
	if (!net)
		return;
	QNetworkRequest req{QUrl(QString::fromLatin1(kLatest))};
	req.setRawHeader("Accept", "application/vnd.github+json");
	req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("MultiBroadcast"));
	QNetworkReply *r = net->get(req);
	connect(r, &QNetworkReply::finished, this, [this, r]() {
		r->deleteLater();
		if (r->error() != QNetworkReply::NoError) {
			blog(LOG_INFO, "[MultiBroadcast] Update check failed: %s", r->errorString().toUtf8().constData());
			return;
		}
		AppSettings::ini().setValue("update/last_check", QDateTime::currentSecsSinceEpoch());
		const QJsonObject o = QJsonDocument::fromJson(r->readAll()).object();
		const QString tag = o.value(QStringLiteral("tag_name")).toString();
		if (o.value(QStringLiteral("draft")).toBool() || o.value(QStringLiteral("prerelease")).toBool())
			return;
		if (!isNewer(tag, QCoreApplication::applicationVersion())) {
			AppSettings::ini().remove("update/seen");
			return;
		}
		AppSettings::ini().setValue("update/seen", tag);
		newVersion = tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag;
		url = o.value(QStringLiteral("html_url")).toString();
		if (url.isEmpty())
			url = QStringLiteral("https://github.com/linviteur/MultiBroadcast/releases/latest");
		blog(LOG_INFO, "[MultiBroadcast] Newer version available: %s", newVersion.toUtf8().constData());
		emit updateAvailable(newVersion, url);
	});
}

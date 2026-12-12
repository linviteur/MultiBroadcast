// SPDX-License-Identifier: GPL-2.0-or-later
#include "LiveDetails.hpp"
#include "AppSettings.hpp"
#include "Dialogs.hpp"
#include "Lang.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRandomGenerator>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrlQuery>
#include <QVBoxLayout>

#include <obs.h>

#include <memory>

namespace {
const char *kRefreshSecret = "youtube_refresh_token";
const char *kClientSecret = "youtube_client_secret";
const char *kScope = "https://www.googleapis.com/auth/youtube";

QString randomString(int n)
{
	static const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";
	QString s;
	for (int i = 0; i < n; ++i)
		s += QLatin1Char(chars[QRandomGenerator::system()->bounded(int(sizeof(chars) - 1))]);
	return s;
}

QString apiError(QNetworkReply *r, const QByteArray &body)
{
	const QJsonObject o = QJsonDocument::fromJson(body).object();
	QString msg = o.value(QStringLiteral("error")).toObject().value(QStringLiteral("message")).toString();
	if (msg.isEmpty())
		msg = o.value(QStringLiteral("error_description")).toString();
	if (msg.isEmpty())
		msg = r->errorString();
	return msg;
}

QNetworkRequest jsonRequest(const QUrl &url, const QString &token)
{
	QNetworkRequest req(url);
	req.setRawHeader("Authorization", "Bearer " + token.toUtf8());
	req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
	return req;
}
} // namespace

YouTubeAccount &YouTubeAccount::get()
{
	static YouTubeAccount a;
	return a;
}

QNetworkAccessManager *YouTubeAccount::network()
{
	if (!net)
		net = new QNetworkAccessManager(this);
	return net;
}

QString YouTubeAccount::clientId()
{
	return AppSettings::ini().value("youtube/client_id").toString().trimmed();
}

QString YouTubeAccount::clientSecret()
{
	return SecureStore::secret(QString::fromLatin1(kClientSecret));
}

void YouTubeAccount::setClient(const QString &id, const QString &secret)
{
	if (id.trimmed() != clientId())
		get().disconnectAccount(); // a token belongs to one client
	AppSettings::ini().setValue("youtube/client_id", id.trimmed());
	if (secret.trimmed().isEmpty())
		SecureStore::removeSecret(QString::fromLatin1(kClientSecret));
	else
		SecureStore::setSecret(QString::fromLatin1(kClientSecret), secret.trimmed());
}

bool YouTubeAccount::isConnected() const
{
	return !SecureStore::secret(QString::fromLatin1(kRefreshSecret)).isEmpty();
}

void YouTubeAccount::disconnectAccount()
{
	SecureStore::removeSecret(QString::fromLatin1(kRefreshSecret));
	accessToken.clear();
	tokenExpiry = 0;
}

void YouTubeAccount::connectAccount(std::function<void(bool, QString)> done)
{
	if (clientId().isEmpty()) {
		done(false, T("mb.yt.err.noclient"));
		return;
	}
	delete server;
	server = new QTcpServer(this);
	if (!server->listen(QHostAddress::LocalHost, 0)) {
		done(false, server->errorString());
		return;
	}
	const QString redirect = QStringLiteral("http://127.0.0.1:%1").arg(server->serverPort());
	const QString verifier = randomString(64);
	const QString state = randomString(24);
	const QByteArray challenge = QCryptographicHash::hash(verifier.toLatin1(), QCryptographicHash::Sha256)
					     .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);

	QUrl auth(QStringLiteral("https://accounts.google.com/o/oauth2/v2/auth"));
	QUrlQuery q;
	q.addQueryItem(QStringLiteral("client_id"), clientId());
	q.addQueryItem(QStringLiteral("redirect_uri"), redirect);
	q.addQueryItem(QStringLiteral("response_type"), QStringLiteral("code"));
	q.addQueryItem(QStringLiteral("scope"), QString::fromLatin1(kScope));
	q.addQueryItem(QStringLiteral("code_challenge"), QString::fromLatin1(challenge));
	q.addQueryItem(QStringLiteral("code_challenge_method"), QStringLiteral("S256"));
	q.addQueryItem(QStringLiteral("access_type"), QStringLiteral("offline"));
	q.addQueryItem(QStringLiteral("prompt"), QStringLiteral("consent"));
	q.addQueryItem(QStringLiteral("state"), state);
	auth.setQuery(q);

	QPointer<QTcpServer> srv = server;
	// Give up after 5 minutes.
	QTimer::singleShot(5 * 60 * 1000, this, [srv]() {
		if (srv)
			srv->close();
	});
	connect(server, &QTcpServer::newConnection, this, [this, srv, redirect, verifier, state, done]() {
		if (!srv)
			return;
		QTcpSocket *sock = srv->nextPendingConnection();
		if (!sock)
			return;
		connect(sock, &QTcpSocket::readyRead, this, [this, srv, sock, redirect, verifier, state, done]() {
			const QByteArray req = sock->readAll();
			const QList<QByteArray> parts = req.split(' ');
			if (parts.size() < 2)
				return;
			const QUrlQuery params(QUrl(QString::fromLatin1(parts[1])).query());
			const QString code = params.queryItemValue(QStringLiteral("code"));
			const bool ok = !code.isEmpty() && params.queryItemValue(QStringLiteral("state")) == state;
			const QByteArray page = "<html><head><meta charset=\"utf-8\"></head><body style=\"font-family:sans-serif\"><h2>" +
						(ok ? T("mb.yt.browser.ok") : T("mb.yt.browser.fail")).toUtf8() +
						"</h2></body></html>";
			sock->write("HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n"
				    "Content-Length: " +
				    QByteArray::number(page.size()) + "\r\n\r\n" + page);
			sock->disconnectFromHost();
			connect(sock, &QTcpSocket::disconnected, sock, &QObject::deleteLater);
			if (parts[1].startsWith("/favicon"))
				return;
			if (srv)
				srv->close();
			if (!ok) {
				done(false, T("mb.yt.err.denied"));
				return;
			}
			QNetworkRequest tr(QUrl(QStringLiteral("https://oauth2.googleapis.com/token")));
			tr.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
			QUrlQuery body;
			body.addQueryItem(QStringLiteral("code"), code);
			body.addQueryItem(QStringLiteral("client_id"), clientId());
			if (!clientSecret().isEmpty())
				body.addQueryItem(QStringLiteral("client_secret"), clientSecret());
			body.addQueryItem(QStringLiteral("redirect_uri"), redirect);
			body.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("authorization_code"));
			body.addQueryItem(QStringLiteral("code_verifier"), verifier);
			QNetworkReply *r = network()->post(tr, body.toString(QUrl::FullyEncoded).toUtf8());
			connect(r, &QNetworkReply::finished, this, [this, r, done]() {
				r->deleteLater();
				const QByteArray data = r->readAll();
				const QJsonObject o = QJsonDocument::fromJson(data).object();
				const QString refresh = o.value(QStringLiteral("refresh_token")).toString();
				if (r->error() != QNetworkReply::NoError || refresh.isEmpty()) {
					done(false, apiError(r, data));
					return;
				}
				SecureStore::setSecret(QString::fromLatin1(kRefreshSecret), refresh);
				accessToken = o.value(QStringLiteral("access_token")).toString();
				tokenExpiry = QDateTime::currentSecsSinceEpoch() + o.value(QStringLiteral("expires_in")).toInt(3600) - 60;
				done(true, T("mb.yt.connected"));
			});
		});
	});
	QDesktopServices::openUrl(auth);
}

void YouTubeAccount::withToken(std::function<void(QString, QString)> cb)
{
	if (!accessToken.isEmpty() && QDateTime::currentSecsSinceEpoch() < tokenExpiry) {
		cb(accessToken, QString());
		return;
	}
	const QString refresh = SecureStore::secret(QString::fromLatin1(kRefreshSecret));
	if (refresh.isEmpty()) {
		cb(QString(), T("mb.yt.err.notconnected"));
		return;
	}
	QNetworkRequest tr(QUrl(QStringLiteral("https://oauth2.googleapis.com/token")));
	tr.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
	QUrlQuery body;
	body.addQueryItem(QStringLiteral("client_id"), clientId());
	if (!clientSecret().isEmpty())
		body.addQueryItem(QStringLiteral("client_secret"), clientSecret());
	body.addQueryItem(QStringLiteral("refresh_token"), refresh);
	body.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("refresh_token"));
	QNetworkReply *r = network()->post(tr, body.toString(QUrl::FullyEncoded).toUtf8());
	connect(r, &QNetworkReply::finished, this, [this, r, cb]() {
		r->deleteLater();
		const QByteArray data = r->readAll();
		const QJsonObject o = QJsonDocument::fromJson(data).object();
		accessToken = o.value(QStringLiteral("access_token")).toString();
		if (r->error() != QNetworkReply::NoError || accessToken.isEmpty()) {
			if (o.value(QStringLiteral("error")).toString() == QStringLiteral("invalid_grant"))
				disconnectAccount(); // access was removed in the Google account
			cb(QString(), apiError(r, data));
			return;
		}
		tokenExpiry = QDateTime::currentSecsSinceEpoch() + o.value(QStringLiteral("expires_in")).toInt(3600) - 60;
		cb(accessToken, QString());
	});
}

void YouTubeAccount::findBroadcast(const QString &token, int attempt, std::function<void(QString, QString)> cb)
{
	// attempt 0: a live that is on air now; attempt 1: the next planned one.
	const QString status = attempt == 0 ? QStringLiteral("active") : QStringLiteral("upcoming");
	QUrl url(QStringLiteral("https://www.googleapis.com/youtube/v3/liveBroadcasts"));
	QUrlQuery q;
	q.addQueryItem(QStringLiteral("part"), QStringLiteral("id"));
	q.addQueryItem(QStringLiteral("broadcastStatus"), status);
	q.addQueryItem(QStringLiteral("broadcastType"), QStringLiteral("all"));
	q.addQueryItem(QStringLiteral("maxResults"), QStringLiteral("5"));
	url.setQuery(q);
	QNetworkReply *r = network()->get(jsonRequest(url, token));
	connect(r, &QNetworkReply::finished, this, [this, r, token, attempt, cb]() {
		r->deleteLater();
		const QByteArray data = r->readAll();
		if (r->error() != QNetworkReply::NoError) {
			cb(QString(), apiError(r, data));
			return;
		}
		const QJsonArray items = QJsonDocument::fromJson(data).object().value(QStringLiteral("items")).toArray();
		if (!items.isEmpty()) {
			cb(items.first().toObject().value(QStringLiteral("id")).toString(), QString());
			return;
		}
		if (attempt == 0) {
			findBroadcast(token, 1, cb);
			return;
		}
		cb(QString(), T("mb.yt.err.nolive"));
	});
}

void YouTubeAccount::applyDetails(const QString &title, const QString &description,
				  std::function<void(bool, QString)> done)
{
	if (title.trimmed().isEmpty()) {
		done(false, T("mb.yt.err.notitle"));
		return;
	}
	withToken([this, title, description, done](QString token, QString error) {
		if (token.isEmpty()) {
			done(false, error);
			return;
		}
		findBroadcast(token, 0, [this, token, title, description, done](QString id, QString err) {
			if (id.isEmpty()) {
				done(false, err);
				return;
			}
			QUrl url(QStringLiteral("https://www.googleapis.com/youtube/v3/videos"));
			QUrlQuery q;
			q.addQueryItem(QStringLiteral("part"), QStringLiteral("snippet"));
			q.addQueryItem(QStringLiteral("id"), id);
			url.setQuery(q);
			QNetworkReply *r = network()->get(jsonRequest(url, token));
			connect(r, &QNetworkReply::finished, this, [this, r, id, token, title, description, done]() {
				r->deleteLater();
				const QByteArray data = r->readAll();
				const QJsonObject old = QJsonDocument::fromJson(data)
								.object()
								.value(QStringLiteral("items"))
								.toArray()
								.at(0)
								.toObject()
								.value(QStringLiteral("snippet"))
								.toObject();
				if (r->error() != QNetworkReply::NoError) {
					done(false, apiError(r, data));
					return;
				}
				// The update replaces the whole snippet: keep category, tags and language.
				QJsonObject snippet;
				snippet.insert(QStringLiteral("title"), title.trimmed().left(100));
				snippet.insert(QStringLiteral("description"), description.left(5000));
				snippet.insert(QStringLiteral("categoryId"),
					       old.value(QStringLiteral("categoryId")).toString(QStringLiteral("20")));
				for (const char *k : {"tags", "defaultLanguage", "defaultAudioLanguage"})
					if (old.contains(QLatin1String(k)))
						snippet.insert(QLatin1String(k), old.value(QLatin1String(k)));
				const QJsonObject bodyObj{{QStringLiteral("id"), id}, {QStringLiteral("snippet"), snippet}};
				QUrl put(QStringLiteral("https://www.googleapis.com/youtube/v3/videos?part=snippet"));
				QNetworkReply *u = network()->put(jsonRequest(put, token),
								  QJsonDocument(bodyObj).toJson(QJsonDocument::Compact));
				connect(u, &QNetworkReply::finished, this, [u, done]() {
					u->deleteLater();
					const QByteArray d = u->readAll();
					if (u->error() != QNetworkReply::NoError)
						done(false, apiError(u, d));
					else
						done(true, T("mb.yt.applied"));
				});
			});
		});
	});
}

void YouTubeAccount::applyOnLive()
{
	if (!isConnected() || !AppSettings::ini().value("live/auto_apply", false).toBool())
		return;
	const QString title = AppSettings::ini().value("live/title").toString();
	const QString desc = AppSettings::ini().value("live/description").toString();
	if (title.trimmed().isEmpty())
		return;
	// YouTube needs a little time to see the new live; try a few times.
	auto attempt = std::make_shared<std::function<void(int)>>();
	*attempt = [this, title, desc, attempt](int n) {
		QTimer::singleShot(n == 0 ? 20000 : 30000, this, [this, title, desc, attempt, n]() {
			applyDetails(title, desc, [this, attempt, n](bool ok, QString msg) {
				blog(ok ? LOG_INFO : LOG_WARNING, "[MultiBroadcast] YouTube title: %s",
				     msg.toUtf8().constData());
				if (ok || n >= 4)
					emit notice(QStringLiteral("YouTube: ") + msg);
				else
					(*attempt)(n + 1);
			});
		});
	};
	(*attempt)(0);
}

/* ------------------------------------------------------------------------- */

LiveDetailsDialog::LiveDetailsDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.live.title"));
	resize(620, 0);
	auto *v = new QVBoxLayout(this);
	QSettings &ini = AppSettings::ini();

	auto *intro = new QLabel(T("mb.live.intro"), this);
	intro->setWordWrap(true);
	v->addWidget(intro);

	auto *form = new QFormLayout();
	title = new QLineEdit(ini.value("live/title").toString(), this);
	title->setMaxLength(100);
	form->addRow(T("mb.live.field.title"), title);
	description = new QPlainTextEdit(ini.value("live/description").toString(), this);
	description->setMinimumHeight(140);
	form->addRow(T("mb.live.field.desc"), description);
	v->addLayout(form);

	auto *copyRow = new QHBoxLayout();
	auto *copyTitle = new QPushButton(T("mb.live.copytitle"), this);
	auto *copyDesc = new QPushButton(T("mb.live.copydesc"), this);
	auto *studio = new QPushButton(T("mb.live.studio"), this);
	connect(copyTitle, &QPushButton::clicked, this, [this]() { QApplication::clipboard()->setText(title->text()); });
	connect(copyDesc, &QPushButton::clicked, this,
		[this]() { QApplication::clipboard()->setText(description->toPlainText()); });
	connect(studio, &QPushButton::clicked, this, []() {
		QDesktopServices::openUrl(QUrl(QStringLiteral("https://studio.youtube.com/channel/UC/livestreaming")));
	});
	copyRow->addWidget(copyTitle);
	copyRow->addWidget(copyDesc);
	copyRow->addWidget(studio);
	copyRow->addStretch();
	v->addLayout(copyRow);
	auto *otherHint = new QLabel(T("mb.live.others"), this);
	otherHint->setWordWrap(true);
	otherHint->setObjectName(QStringLiteral("hint"));
	v->addWidget(otherHint);

	auto *box = new QGroupBox(T("mb.live.auto.group"), this);
	auto *bv = new QVBoxLayout(box);
	accountState = new QLabel(box);
	accountState->setWordWrap(true);
	bv->addWidget(accountState);
	auto *btnRow = new QHBoxLayout();
	connectBtn = new QPushButton(box);
	applyBtn = new QPushButton(T("mb.live.apply"), box);
	btnRow->addWidget(connectBtn);
	btnRow->addWidget(applyBtn);
	btnRow->addStretch();
	bv->addLayout(btnRow);
	autoApply = new QCheckBox(T("mb.live.autoapply"), box);
	autoApply->setChecked(ini.value("live/auto_apply", false).toBool());
	bv->addWidget(autoApply);
	result = new QLabel(box);
	result->setWordWrap(true);
	bv->addWidget(result);

	auto *adv = new QGroupBox(T("mb.live.client.group"), box);
	adv->setCheckable(true);
	adv->setChecked(YouTubeAccount::clientId().isEmpty());
	auto *af = new QFormLayout(adv);
	auto *help = new QLabel(T("mb.live.client.help"), adv);
	help->setWordWrap(true);
	help->setTextFormat(Qt::RichText);
	help->setOpenExternalLinks(true);
	help->setObjectName(QStringLiteral("hint"));
	af->addRow(help);
	clientIdEdit = new QLineEdit(YouTubeAccount::clientId(), adv);
	af->addRow(T("mb.live.client.id"), clientIdEdit);
	clientSecretEdit = new QLineEdit(YouTubeAccount::clientSecret(), adv);
	af->addRow(T("mb.live.client.secret"), makeSecretField(clientSecretEdit, adv));
	bv->addWidget(adv);
	v->addWidget(box);

	connect(connectBtn, &QPushButton::clicked, this, [this]() {
		YouTubeAccount &a = YouTubeAccount::get();
		if (a.isConnected()) {
			a.disconnectAccount();
			refreshAccount();
			return;
		}
		YouTubeAccount::setClient(clientIdEdit->text(), clientSecretEdit->text());
		result->setText(T("mb.yt.waiting"));
		QPointer<LiveDetailsDialog> self = this;
		a.connectAccount([self](bool, QString msg) {
			if (!self)
				return;
			self->result->setText(msg);
			self->refreshAccount();
		});
	});
	connect(applyBtn, &QPushButton::clicked, this, [this]() {
		saveFields();
		result->setText(T("mb.yt.applying"));
		applyBtn->setEnabled(false);
		QPointer<LiveDetailsDialog> self = this;
		YouTubeAccount::get().applyDetails(title->text(), description->toPlainText(), [self](bool, QString msg) {
			if (!self)
				return;
			self->result->setText(msg);
			self->applyBtn->setEnabled(true);
		});
	});

	auto *bb = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
	connect(bb, &QDialogButtonBox::accepted, this, [this]() {
		saveFields();
		accept();
	});
	connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
	v->addWidget(bb);
	refreshAccount();
}

void LiveDetailsDialog::saveFields()
{
	QSettings &ini = AppSettings::ini();
	ini.setValue("live/title", title->text().trimmed());
	ini.setValue("live/description", description->toPlainText());
	ini.setValue("live/auto_apply", autoApply->isChecked());
	if (!YouTubeAccount::get().isConnected() || clientIdEdit->text().trimmed() == YouTubeAccount::clientId())
		YouTubeAccount::setClient(clientIdEdit->text(), clientSecretEdit->text());
	ini.sync();
}

void LiveDetailsDialog::refreshAccount()
{
	const bool on = YouTubeAccount::get().isConnected();
	accountState->setText(on ? T("mb.live.state.on") : T("mb.live.state.off"));
	connectBtn->setText(on ? T("mb.live.disconnect") : T("mb.live.connect"));
	applyBtn->setEnabled(on);
	autoApply->setEnabled(on);
}

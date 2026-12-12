// SPDX-License-Identifier: GPL-2.0-or-later
#include "RemoteServer.hpp"
#include "AppSettings.hpp"
#include "Ducking.hpp"
#include "Engine.hpp"
#include "Health.hpp"
#include "Lang.hpp"
#include "SceneModel.hpp"
#include "Soundboard.hpp"
#include "StreamManager.hpp"
#include "third_party/qrcodegen.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFile>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkInterface>
#include <QPainter>
#include <QPushButton>
#include <QRandomGenerator>
#include <QTcpServer>
#include <QTcpSocket>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace {
constexpr quint16 kDefaultPort = 4466;
constexpr int kMaxMessage = 64 * 1024;
constexpr int kMaxClients = 8;

const char *stateKey(DestState s)
{
	switch (s) {
	case DestState::Off:
		return "off";
	case DestState::Ready:
		return "ready";
	case DestState::NoKey:
		return "nokey";
	case DestState::Connecting:
		return "connecting";
	case DestState::Live:
		return "live";
	case DestState::Reconnecting:
		return "reconnecting";
	case DestState::Error:
		return "error";
	}
	return "off";
}

const char *levelKey(HealthLevel l)
{
	switch (l) {
	case HealthLevel::Good:
		return "good";
	case HealthLevel::Warning:
		return "warning";
	case HealthLevel::Bad:
		return "bad";
	default:
		return "idle";
	}
}

double sourceDb(obs_source_t *s)
{
	if (!s)
		return 0.0;
	const float mul = obs_source_get_volume(s);
	return mul <= 0.0f ? -60.0 : double(obs_mul_to_db(mul));
}

void meterCallback(void *param, const float[MAX_AUDIO_CHANNELS], const float peak[MAX_AUDIO_CHANNELS],
		   const float[MAX_AUDIO_CHANNELS])
{
	auto *slot = static_cast<std::atomic<float> *>(param);
	float p = std::max(peak[0], peak[1]);
	if (!std::isfinite(p))
		p = -100.0f;
	slot->store(p);
}

void audioChanged(void *p, calldata_t *)
{
	auto *self = static_cast<RemoteServer *>(p);
	QMetaObject::invokeMethod(self, [self]() { emit self->audioTouched(); }, Qt::QueuedConnection);
}

QString mimeFor(const QString &path)
{
	if (path.endsWith(QStringLiteral(".html")))
		return QStringLiteral("text/html; charset=utf-8");
	if (path.endsWith(QStringLiteral(".js")))
		return QStringLiteral("text/javascript; charset=utf-8");
	if (path.endsWith(QStringLiteral(".css")))
		return QStringLiteral("text/css; charset=utf-8");
	if (path.endsWith(QStringLiteral(".json")))
		return QStringLiteral("application/manifest+json");
	if (path.endsWith(QStringLiteral(".png")))
		return QStringLiteral("image/png");
	if (path.endsWith(QStringLiteral(".svg")))
		return QStringLiteral("image/svg+xml");
	return QStringLiteral("application/octet-stream");
}
} // namespace

RemoteServer &RemoteServer::get()
{
	static RemoteServer r;
	return r;
}

bool RemoteServer::enabled()
{
	return AppSettings::ini().value("remote/enabled", false).toBool();
}

void RemoteServer::setEnabled(bool on)
{
	AppSettings::ini().setValue("remote/enabled", on);
	if (on)
		listen();
	else
		stop();
}

QString RemoteServer::token()
{
	QString t = SecureStore::secret(QStringLiteral("remote_code"));
	if (t.isEmpty()) {
		static const char chars[] = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";
		for (int i = 0; i < 20; ++i)
			t += QLatin1Char(chars[QRandomGenerator::system()->bounded(int(sizeof(chars) - 1))]);
		SecureStore::setSecret(QStringLiteral("remote_code"), t);
	}
	return t;
}

void RemoteServer::newCode()
{
	SecureStore::removeSecret(QStringLiteral("remote_code"));
	token();
	const QList<QTcpSocket *> all = clients.keys();
	for (QTcpSocket *s : all)
		closeClient(s, 4401);
}

quint16 RemoteServer::port() const
{
	return quint16(AppSettings::ini().value("remote/port", kDefaultPort).toUInt());
}

bool RemoteServer::isListening() const
{
	return server && server->isListening();
}

int RemoteServer::clientCount() const
{
	int n = 0;
	for (const Client &c : clients)
		if (c.authed)
			n++;
	return n;
}

QStringList RemoteServer::urls() const
{
	QStringList out;
	for (const QNetworkInterface &nif : QNetworkInterface::allInterfaces()) {
		const auto flags = nif.flags();
		if (!(flags & QNetworkInterface::IsUp) || !(flags & QNetworkInterface::IsRunning) ||
		    (flags & QNetworkInterface::IsLoopBack))
			continue;
		// Skip virtual adapters (VPN, Hyper-V, VirtualBox...) when we can tell.
		const QString n = nif.humanReadableName().toLower();
		if (n.contains(QStringLiteral("vethernet")) || n.contains(QStringLiteral("virtualbox")) ||
		    n.contains(QStringLiteral("vmware")) || n.contains(QStringLiteral("loopback")))
			continue;
		for (const QNetworkAddressEntry &e : nif.addressEntries()) {
			const QHostAddress a = e.ip();
			if (a.protocol() != QAbstractSocket::IPv4Protocol || a.isLoopback() || a.isLinkLocal())
				continue;
			out << QStringLiteral("http://%1:%2/#%3").arg(a.toString()).arg(port()).arg(token());
		}
	}
	return out;
}

/* ------------------------------------------------------------------------- */

void RemoteServer::start()
{
	stateTimer.setSingleShot(true);
	stateTimer.setInterval(150);
	connect(&stateTimer, &QTimer::timeout, this, [this]() { broadcast(stateJson()); }, Qt::UniqueConnection);
	tickTimer.setInterval(1000);
	connect(&tickTimer, &QTimer::timeout, this, [this]() { broadcast(stateJson()); }, Qt::UniqueConnection);
	levelTimer.setInterval(70);
	connect(&levelTimer, &QTimer::timeout, this, &RemoteServer::sendLevels, Qt::UniqueConnection);
	if (enabled())
		listen();
}

void RemoteServer::listen()
{
	if (isListening())
		return;
	if (!server) {
		server = new QTcpServer(this);
		connect(server, &QTcpServer::newConnection, this, &RemoteServer::onNewConnection);
	}
	if (!server->listen(QHostAddress::AnyIPv4, port())) {
		error = server->errorString();
		blog(LOG_WARNING, "[MultiBroadcast] Tablet remote could not start: %s", error.toUtf8().constData());
		emit listeningChanged();
		return;
	}
	error.clear();
	blog(LOG_INFO, "[MultiBroadcast] Tablet remote listening on port %d", int(port()));

	// Push changes to the tablets.
	auto push = [this]() { scheduleState(); };
	hooks << connect(this, &RemoteServer::audioTouched, this, push);
	StreamManager &sm = StreamManager::get();
	hooks << connect(&sm, &StreamManager::destinationStateChanged, this, push);
	hooks << connect(&sm, &StreamManager::destinationsChanged, this, push);
	hooks << connect(&sm, &StreamManager::liveChanged, this, push);
	hooks << connect(&sm, &StreamManager::recordingChanged, this, push);
	hooks << connect(&sm, &StreamManager::testChanged, this, push);
	hooks << connect(&SceneModel::get(), &SceneModel::scenesChanged, this, push);
	hooks << connect(&SceneModel::get(), &SceneModel::currentChanged, this, push);
	hooks << connect(&Soundboard::get(), &Soundboard::changed, this, push);
	ChatHub &ch = ChatHub::get();
	hooks << connect(&ch, &ChatHub::statusChanged, this, push);
	hooks << connect(&ch, &ChatHub::runningChanged, this, push);
	hooks << connect(&ch, &ChatHub::pinnedChanged, this, push);
	hooks << connect(&ch, &ChatHub::messageAdded, this, [this](const ChatMessage &m) {
		chatLog.append({++chatSeq, m});
		while (chatLog.size() > 300)
			chatLog.removeFirst();
		QJsonObject o{{QStringLiteral("t"), QStringLiteral("chat")}};
		o.insert(QStringLiteral("m"), chatJson(chatSeq, m));
		broadcast(o);
	});
	// Mute and volume changes made on the PC.
	for (obs_source_t *src : {Engine::get().micAudio(), Engine::get().desktopAudio()}) {
		if (!src)
			continue;
		signal_handler_connect(obs_source_get_signal_handler(src), "mute", audioChanged, this);
		signal_handler_connect(obs_source_get_signal_handler(src), "volume", audioChanged, this);
	}
	attachMeters();
	tickTimer.start();
	emit listeningChanged();
}

void RemoteServer::stop()
{
	const QList<QTcpSocket *> all = clients.keys();
	for (QTcpSocket *s : all)
		closeClient(s, 1001);
	clients.clear();
	if (server)
		server->close();
	for (const auto &h : hooks)
		disconnect(h);
	for (obs_source_t *src : {Engine::get().micAudio(), Engine::get().desktopAudio()}) {
		if (!src)
			continue;
		signal_handler_disconnect(obs_source_get_signal_handler(src), "mute", audioChanged, this);
		signal_handler_disconnect(obs_source_get_signal_handler(src), "volume", audioChanged, this);
	}
	hooks.clear();
	tickTimer.stop();
	levelTimer.stop();
	detachMeters();
	emit listeningChanged();
	emit clientsChanged();
}

void RemoteServer::attachMeters()
{
	detachMeters();
	obs_source_t *srcs[2] = {Engine::get().micAudio(), Engine::get().desktopAudio()};
	for (int i = 0; i < 2; ++i) {
		if (!srcs[i])
			continue;
		meters[i] = obs_volmeter_create(OBS_FADER_LOG);
		obs_volmeter_add_callback(meters[i], meterCallback, &peaks[i]);
		obs_volmeter_attach_source(meters[i], srcs[i]);
	}
}

void RemoteServer::detachMeters()
{
	for (int i = 0; i < 2; ++i) {
		if (!meters[i])
			continue;
		obs_volmeter_remove_callback(meters[i], meterCallback, &peaks[i]);
		obs_volmeter_detach_source(meters[i]);
		obs_volmeter_destroy(meters[i]);
		meters[i] = nullptr;
		peaks[i].store(-100.0f);
	}
}

/* ------------------------------------------------------------------------- */
/* Connections                                                               */

void RemoteServer::onNewConnection()
{
	while (QTcpSocket *s = server->nextPendingConnection()) {
		if (clients.size() >= kMaxClients) {
			s->abort();
			s->deleteLater();
			continue;
		}
		clients.insert(s, Client{s, {}, false, false, {}});
		connect(s, &QTcpSocket::readyRead, this, [this, s]() { onReadyRead(s); });
		connect(s, &QTcpSocket::disconnected, this, [this, s]() {
			const bool wasAuthed = clients.value(s).authed;
			clients.remove(s);
			s->deleteLater();
			if (wasAuthed)
				emit clientsChanged();
			if (clientCount() == 0)
				levelTimer.stop();
		});
	}
}

void RemoteServer::onReadyRead(QTcpSocket *s)
{
	auto it = clients.find(s);
	if (it == clients.end())
		return;
	it->buffer += s->readAll();
	if (it->buffer.size() > kMaxMessage * 2) {
		closeClient(s, 1009);
		return;
	}
	if (it->websocket)
		handleFrames(*it);
	else
		handleHttp(*it);
}

void RemoteServer::handleHttp(Client &c)
{
	const int end = int(c.buffer.indexOf("\r\n\r\n"));
	if (end < 0)
		return;
	const QByteArray head = c.buffer.left(end);
	c.buffer.remove(0, end + 4);
	const QList<QByteArray> lines = head.split('\n');
	const QList<QByteArray> first = lines.value(0).trimmed().split(' ');
	if (first.size() < 2 || first[0] != "GET") {
		c.socket->write("HTTP/1.1 405 Method Not Allowed\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
		c.socket->disconnectFromHost();
		return;
	}
	QHash<QByteArray, QByteArray> headers;
	for (int i = 1; i < lines.size(); ++i) {
		const int colon = int(lines[i].indexOf(':'));
		if (colon > 0)
			headers.insert(lines[i].left(colon).trimmed().toLower(), lines[i].mid(colon + 1).trimmed());
	}
	QString path = QString::fromUtf8(first[1]);
	const int q = int(path.indexOf(QLatin1Char('?')));
	if (q >= 0)
		path.truncate(q);

	if (path == QStringLiteral("/ws") && headers.value("upgrade").toLower() == "websocket") {
		const QByteArray key = headers.value("sec-websocket-key");
		const QByteArray accept =
			QCryptographicHash::hash(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11", QCryptographicHash::Sha1)
				.toBase64();
		c.socket->write("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
				"Sec-WebSocket-Accept: " +
				accept + "\r\n\r\n");
		c.websocket = true;
		if (!c.buffer.isEmpty())
			handleFrames(c);
		return;
	}
	serveFile(c.socket, path);
}

void RemoteServer::serveFile(QTcpSocket *s, const QString &pathIn)
{
	QString path = pathIn;
	if (path == QStringLiteral("/"))
		path = QStringLiteral("/index.html");
	QFile f(QStringLiteral(":/remote") + path);
	if (path.contains(QStringLiteral("..")) || !f.open(QIODevice::ReadOnly)) {
		s->write("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
		s->disconnectFromHost();
		return;
	}
	const QByteArray body = f.readAll();
	s->write("HTTP/1.1 200 OK\r\nContent-Type: " + mimeFor(path).toUtf8() +
		 "\r\nCache-Control: no-cache\r\nContent-Length: " + QByteArray::number(body.size()) +
		 "\r\nConnection: close\r\n\r\n" + body);
	s->disconnectFromHost();
}

void RemoteServer::handleFrames(Client &c)
{
	QTcpSocket *const sock = c.socket; // c may be gone after a message closes the connection
	for (;;) {
		QByteArray &b = c.buffer;
		if (b.size() < 2)
			return;
		const quint8 b0 = quint8(b[0]), b1 = quint8(b[1]);
		const bool fin = b0 & 0x80;
		const quint8 opcode = b0 & 0x0F;
		const bool masked = b1 & 0x80;
		qint64 len = b1 & 0x7F;
		int pos = 2;
		if (len == 126) {
			if (b.size() < 4)
				return;
			len = (quint8(b[2]) << 8) | quint8(b[3]);
			pos = 4;
		} else if (len == 127) {
			closeClient(c.socket, 1009); // nothing we expect is that big
			return;
		}
		if (!masked || len > kMaxMessage) {
			closeClient(c.socket, 1002);
			return;
		}
		if (b.size() < pos + 4 + len)
			return;
		const QByteArray mask = b.mid(pos, 4);
		QByteArray payload = b.mid(pos + 4, int(len));
		for (int i = 0; i < payload.size(); ++i)
			payload[i] = char(payload[i] ^ mask[i % 4]);
		b.remove(0, pos + 4 + int(len));

		switch (opcode) {
		case 0x0: // continuation
		case 0x1: // text
			c.fragments += payload;
			if (c.fragments.size() > kMaxMessage) {
				closeClient(c.socket, 1009);
				return;
			}
			if (fin) {
				const QByteArray msg = c.fragments;
				c.fragments.clear();
				handleMessage(c, msg);
				if (!clients.contains(sock) || sock->state() != QAbstractSocket::ConnectedState)
					return;
			}
			break;
		case 0x8: // close
			closeClient(c.socket, 1000);
			return;
		case 0x9: // ping
			sendFrame(c.socket, 0xA, payload);
			break;
		default:
			break;
		}
	}
}

void RemoteServer::sendFrame(QTcpSocket *s, quint8 opcode, const QByteArray &payload)
{
	QByteArray f;
	f.append(char(0x80 | opcode));
	const qsizetype n = payload.size();
	if (n < 126) {
		f.append(char(n));
	} else if (n < 65536) {
		f.append(char(126));
		f.append(char((n >> 8) & 0xFF));
		f.append(char(n & 0xFF));
	} else {
		f.append(char(127));
		for (int i = 7; i >= 0; --i)
			f.append(char((quint64(n) >> (8 * i)) & 0xFF));
	}
	f.append(payload);
	s->write(f);
}

void RemoteServer::send(QTcpSocket *s, const QJsonObject &o)
{
	sendFrame(s, 0x1, QJsonDocument(o).toJson(QJsonDocument::Compact));
}

void RemoteServer::broadcast(const QJsonObject &o)
{
	if (clients.isEmpty())
		return;
	const QByteArray text = QJsonDocument(o).toJson(QJsonDocument::Compact);
	for (const Client &c : clients)
		if (c.authed)
			sendFrame(c.socket, 0x1, text);
}

void RemoteServer::closeClient(QTcpSocket *s, int code)
{
	if (!s)
		return;
	if (clients.value(s).websocket) {
		QByteArray p;
		p.append(char((code >> 8) & 0xFF));
		p.append(char(code & 0xFF));
		sendFrame(s, 0x8, p);
		s->flush();
	}
	s->disconnectFromHost();
}

void RemoteServer::scheduleState()
{
	if (clientCount() > 0 && !stateTimer.isActive())
		stateTimer.start();
}

/* ------------------------------------------------------------------------- */
/* Messages                                                                  */

void RemoteServer::handleMessage(Client &c, const QByteArray &text)
{
	const QJsonObject msg = QJsonDocument::fromJson(text).object();
	const QString cmd = msg.value(QStringLiteral("cmd")).toString();
	if (!c.authed) {
		const QString addr = c.socket->peerAddress().toString();
		if (badTries.value(addr) >= 10) {
			closeClient(c.socket, 4429);
			return;
		}
		if (cmd != QStringLiteral("hello") || msg.value(QStringLiteral("code")).toString() != token()) {
			badTries[addr]++;
			blog(LOG_WARNING, "[MultiBroadcast] Tablet remote: wrong code from %s", addr.toUtf8().constData());
			closeClient(c.socket, 4401);
			return;
		}
		badTries.remove(addr);
		c.authed = true;
		blog(LOG_INFO, "[MultiBroadcast] Tablet remote: %s connected", addr.toUtf8().constData());
		emit clientsChanged();
		levelTimer.start();
		send(c.socket, stateJson());
		QJsonArray recent;
		for (qsizetype i = std::max<qsizetype>(0, chatLog.size() - 100); i < chatLog.size(); ++i)
			recent.append(chatJson(chatLog[i].first, chatLog[i].second));
		send(c.socket, QJsonObject{{QStringLiteral("t"), QStringLiteral("chatlog")}, {QStringLiteral("list"), recent}});
		return;
	}
	if (cmd == QStringLiteral("ping")) {
		send(c.socket, QJsonObject{{QStringLiteral("t"), QStringLiteral("pong")}});
		return;
	}
	QJsonObject result = runCommand(msg);
	result.insert(QStringLiteral("t"), QStringLiteral("result"));
	result.insert(QStringLiteral("cmd"), cmd);
	if (msg.contains(QStringLiteral("rid")))
		result.insert(QStringLiteral("rid"), msg.value(QStringLiteral("rid")));
	send(c.socket, result);
	scheduleState();
}

QJsonObject RemoteServer::runCommand(const QJsonObject &m)
{
	const QString cmd = m.value(QStringLiteral("cmd")).toString();
	StreamManager &sm = StreamManager::get();
	auto ok = [](bool v, const QString &err = QString()) {
		QJsonObject o{{QStringLiteral("ok"), v}};
		if (!err.isEmpty())
			o.insert(QStringLiteral("error"), err);
		return o;
	};
	auto audioSource = [&m]() -> obs_source_t * {
		const QString s = m.value(QStringLiteral("src")).toString();
		if (s == QStringLiteral("mic"))
			return Engine::get().micAudio();
		if (s == QStringLiteral("desktop"))
			return Engine::get().desktopAudio();
		return nullptr;
	};

	if (cmd == QStringLiteral("golive")) {
		if (sm.isLive())
			return ok(true);
		if (sm.isTesting())
			sm.stopTest();
		QString err;
		const bool started = sm.startLive(&err);
		blog(LOG_INFO, "[MultiBroadcast] Tablet remote: go live (%s)", started ? "ok" : "failed");
		return ok(started, err);
	}
	if (cmd == QStringLiteral("stopall")) {
		if (sm.isLive())
			sm.stopLive();
		blog(LOG_INFO, "[MultiBroadcast] Tablet remote: stop all");
		return ok(true);
	}
	if (cmd == QStringLiteral("dest")) {
		const QString id = m.value(QStringLiteral("id")).toString();
		if (!sm.find(id))
			return ok(false, T("mb.remote.err.unknown"));
		sm.setEnabled(id, m.value(QStringLiteral("on")).toBool());
		return ok(true);
	}
	if (cmd == QStringLiteral("reconnect")) {
		sm.reconnect(m.value(QStringLiteral("id")).toString());
		return ok(true);
	}
	if (cmd == QStringLiteral("key")) {
		const QString id = m.value(QStringLiteral("id")).toString();
		const QString key = m.value(QStringLiteral("key")).toString().trimmed();
		if (!sm.find(id) || key.isEmpty() || key.size() > 512)
			return ok(false, T("mb.remote.err.key"));
		sm.setKey(id, key);
		sm.changed(id);
		blog(LOG_INFO, "[MultiBroadcast] Tablet remote: stream key updated for one platform");
		return ok(true);
	}
	if (cmd == QStringLiteral("record")) {
		if (m.value(QStringLiteral("on")).toBool() && !sm.isRecording()) {
			QString err;
			return ok(sm.startRecording(&err), err);
		}
		if (!m.value(QStringLiteral("on")).toBool() && sm.isRecording())
			sm.stopRecording();
		return ok(true);
	}
	if (cmd == QStringLiteral("test")) {
		if (m.value(QStringLiteral("on")).toBool() && !sm.isTesting() && !sm.isLive()) {
			QString err;
			return ok(sm.startTest(&err), err);
		}
		if (!m.value(QStringLiteral("on")).toBool() && sm.isTesting())
			sm.stopTest();
		return ok(true);
	}
	if (cmd == QStringLiteral("scene")) {
		const int i = m.value(QStringLiteral("index")).toInt(-1);
		if (i < 0 || i >= SceneModel::get().count())
			return ok(false);
		SceneModel::get().setCurrent(i);
		return ok(true);
	}
	if (cmd == QStringLiteral("volume")) {
		obs_source_t *s = audioSource();
		if (!s)
			return ok(false);
		const double db = std::clamp(m.value(QStringLiteral("db")).toDouble(), -60.0, 6.0);
		obs_source_set_volume(s, db <= -59.5 ? 0.0f : obs_db_to_mul(float(db)));
		return ok(true);
	}
	if (cmd == QStringLiteral("mute")) {
		obs_source_t *s = audioSource();
		if (!s)
			return ok(false);
		obs_source_set_muted(s, m.value(QStringLiteral("on")).toBool());
		return ok(true);
	}
	if (cmd == QStringLiteral("noise")) {
		Engine::get().setNoiseSuppression(m.value(QStringLiteral("on")).toBool());
		return ok(true);
	}
	if (cmd == QStringLiteral("duck")) {
		Ducker::get().setEnabled(m.value(QStringLiteral("on")).toBool());
		return ok(true);
	}
	if (cmd == QStringLiteral("sb.play")) {
		Soundboard::get().play(m.value(QStringLiteral("pad")).toInt(-1));
		return ok(true);
	}
	if (cmd == QStringLiteral("sb.stop")) {
		Soundboard::get().stopAll();
		return ok(true);
	}
	if (cmd == QStringLiteral("sb.master")) {
		Soundboard::get().setMasterDb(std::clamp(m.value(QStringLiteral("db")).toDouble(), -40.0, 6.0));
		return ok(true);
	}
	if (cmd == QStringLiteral("sb.mute")) {
		Soundboard::get().setMuted(m.value(QStringLiteral("on")).toBool());
		return ok(true);
	}
	if (cmd == QStringLiteral("pin")) {
		const int seq = m.value(QStringLiteral("seq")).toInt(-1);
		for (const auto &p : chatLog)
			if (p.first == seq) {
				ChatHub::get().pin(p.second);
				return ok(true);
			}
		return ok(false);
	}
	if (cmd == QStringLiteral("unpin")) {
		ChatHub::get().unpin();
		return ok(true);
	}
	if (cmd == QStringLiteral("chat")) {
		if (m.value(QStringLiteral("on")).toBool())
			ChatHub::get().connectAll();
		else
			ChatHub::get().disconnectAll();
		return ok(true);
	}
	return ok(false, QStringLiteral("unknown command"));
}

void RemoteServer::sendLevels()
{
	if (clientCount() == 0) {
		levelTimer.stop();
		return;
	}
	const QJsonObject o{{QStringLiteral("t"), QStringLiteral("levels")},
			    {QStringLiteral("mic"), std::round(double(peaks[0].load()) * 10.0) / 10.0},
			    {QStringLiteral("desktop"), std::round(double(peaks[1].load()) * 10.0) / 10.0}};
	broadcast(o);
}

QJsonObject RemoteServer::chatJson(int seq, const ChatMessage &m) const
{
	const char *src = m.source == ChatSource::YouTube  ? "yt"
			  : m.source == ChatSource::TikTok ? "tt"
							   : "app";
	const char *kind = "msg";
	switch (m.kind) {
	case ChatKind::Paid:
		kind = "paid";
		break;
	case ChatKind::Member:
		kind = "member";
		break;
	case ChatKind::Gift:
		kind = "gift";
		break;
	case ChatKind::Follow:
		kind = "follow";
		break;
	case ChatKind::Share:
		kind = "share";
		break;
	default:
		break;
	}
	return QJsonObject{{QStringLiteral("seq"), seq},
			   {QStringLiteral("src"), QLatin1String(src)},
			   {QStringLiteral("kind"), QLatin1String(kind)},
			   {QStringLiteral("author"), m.author},
			   {QStringLiteral("text"), m.text},
			   {QStringLiteral("extra"), m.extra},
			   {QStringLiteral("time"), double(m.time)}};
}

QJsonObject RemoteServer::stateJson() const
{
	StreamManager &sm = StreamManager::get();
	const HealthMonitor &hm = HealthMonitor::get();
	QJsonObject o;
	o.insert(QStringLiteral("t"), QStringLiteral("state"));
	o.insert(QStringLiteral("lang"), Lang::language());
	o.insert(QStringLiteral("now"), double(QDateTime::currentMSecsSinceEpoch()));
	o.insert(QStringLiteral("live"), sm.isLive());
	o.insert(QStringLiteral("liveSeconds"), double(sm.liveSeconds()));
	o.insert(QStringLiteral("recording"), sm.isRecording());
	o.insert(QStringLiteral("recSeconds"), double(sm.recordSeconds()));
	o.insert(QStringLiteral("testing"), sm.isTesting());
	o.insert(QStringLiteral("health"), QLatin1String(levelKey(hm.level())));
	o.insert(QStringLiteral("problems"), QJsonArray::fromStringList(hm.problems()));

	QJsonArray dests;
	for (const auto &d : sm.destinations()) {
		const DestHealth h = hm.destinations().value(d->id);
		dests.append(QJsonObject{
			{QStringLiteral("id"), d->id},
			{QStringLiteral("name"), d->name.isEmpty() ? StreamManager::platformName(d->platform) : d->name},
			{QStringLiteral("platform"), StreamManager::platformKey(d->platform)},
			{QStringLiteral("vertical"), d->layout == Layout::Vertical},
			{QStringLiteral("enabled"), d->enabled},
			{QStringLiteral("state"), QLatin1String(stateKey(d->state))},
			{QStringLiteral("stateText"), StreamManager::stateText(d->state)},
			{QStringLiteral("error"), d->error},
			{QStringLiteral("kbps"), d->kbps},
			{QStringLiteral("droppedPct"), std::round(h.droppedPct * 10.0) / 10.0},
			{QStringLiteral("congestion"), std::round(double(h.congestion) * 100.0) / 100.0},
			{QStringLiteral("health"), QLatin1String(levelKey(h.level))},
			{QStringLiteral("liveSince"), double(d->liveSince)},
			{QStringLiteral("newKeyEachLive"), StreamManager::keyChangesEachLive(d->platform)},
			{QStringLiteral("hasKey"), !sm.key(d->id).isEmpty()},
		});
	}
	o.insert(QStringLiteral("dests"), dests);

	SceneModel &scenes = SceneModel::get();
	QJsonArray names;
	for (int i = 0; i < scenes.count(); ++i)
		names.append(scenes.name(i));
	o.insert(QStringLiteral("scenes"), names);
	o.insert(QStringLiteral("scene"), scenes.current());

	Engine &e = Engine::get();
	auto audio = [](obs_source_t *s) {
		return QJsonObject{{QStringLiteral("db"), std::round(sourceDb(s) * 10.0) / 10.0},
				   {QStringLiteral("muted"), s ? obs_source_muted(s) : true},
				   {QStringLiteral("present"), s != nullptr}};
	};
	o.insert(QStringLiteral("mic"), audio(e.micAudio()));
	o.insert(QStringLiteral("desktop"), audio(e.desktopAudio()));
	o.insert(QStringLiteral("noise"), e.noiseSuppression());
	o.insert(QStringLiteral("duck"), Ducker::get().enabled());

	Soundboard &sb = Soundboard::get();
	QJsonArray pads;
	for (int i = 0; i < Soundboard::kPads; ++i)
		pads.append(QJsonObject{{QStringLiteral("name"), sb.name(i)},
					{QStringLiteral("has"), !sb.file(i).isEmpty()},
					{QStringLiteral("playing"), sb.isPlaying(i)}});
	o.insert(QStringLiteral("pads"), pads);
	o.insert(QStringLiteral("sbMaster"), sb.masterDb());
	o.insert(QStringLiteral("sbMuted"), sb.muted());

	ChatHub &ch = ChatHub::get();
	o.insert(QStringLiteral("chatOn"), ch.isRunning());
	o.insert(QStringLiteral("chatYt"), ch.statusText(ChatSource::YouTube));
	o.insert(QStringLiteral("chatTt"), ch.statusText(ChatSource::TikTok));
	o.insert(QStringLiteral("pinned"), ch.hasPinned() ? ChatHub::lineFor(ch.pinned(), false) : QString());
	return o;
}

/* ------------------------------------------------------------------------- */
/* Window on the PC                                                          */

namespace {
QPixmap qrPixmap(const QString &text, int size)
{
	using qrcodegen::QrCode;
	const QrCode code = QrCode::encodeText(text.toUtf8().constData(), QrCode::Ecc::MEDIUM);
	const int n = code.getSize();
	const int border = 2;
	const int cell = std::max(1, size / (n + 2 * border));
	QPixmap pm((n + 2 * border) * cell, (n + 2 * border) * cell);
	pm.fill(Qt::white);
	QPainter p(&pm);
	p.setPen(Qt::NoPen);
	p.setBrush(Qt::black);
	for (int y = 0; y < n; ++y)
		for (int x = 0; x < n; ++x)
			if (code.getModule(x, y))
				p.drawRect((x + border) * cell, (y + border) * cell, cell, cell);
	return pm;
}
} // namespace

RemoteDialog::RemoteDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.remote.title"));
	resize(560, 0);
	auto *v = new QVBoxLayout(this);
	auto *intro = new QLabel(T("mb.remote.intro"), this);
	intro->setWordWrap(true);
	v->addWidget(intro);

	enable = new QCheckBox(T("mb.remote.enable"), this);
	enable->setChecked(RemoteServer::enabled());
	v->addWidget(enable);

	qr = new QLabel(this);
	qr->setAlignment(Qt::AlignCenter);
	v->addWidget(qr);
	address = new QLabel(this);
	address->setWordWrap(true);
	address->setTextInteractionFlags(Qt::TextSelectableByMouse);
	address->setAlignment(Qt::AlignCenter);
	v->addWidget(address);
	status = new QLabel(this);
	status->setWordWrap(true);
	status->setAlignment(Qt::AlignCenter);
	v->addWidget(status);

	auto *steps = new QLabel(T("mb.remote.steps"), this);
	steps->setWordWrap(true);
	steps->setObjectName(QStringLiteral("hint"));
	v->addWidget(steps);

	auto *row = new QHBoxLayout();
	auto *copy = new QPushButton(T("mb.remote.copy"), this);
	auto *code = new QPushButton(T("mb.remote.newcode"), this);
	row->addWidget(copy);
	row->addWidget(code);
	row->addStretch();
	v->addLayout(row);
	auto *bb = new QDialogButtonBox(QDialogButtonBox::Close, this);
	connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
	v->addWidget(bb);

	RemoteServer &r = RemoteServer::get();
	connect(enable, &QCheckBox::toggled, this, [this](bool on) {
		RemoteServer::get().setEnabled(on);
		refresh();
	});
	connect(copy, &QPushButton::clicked, this, []() {
		const QStringList u = RemoteServer::get().urls();
		if (!u.isEmpty())
			QApplication::clipboard()->setText(u.first());
	});
	connect(code, &QPushButton::clicked, this, [this]() {
		if (QMessageBox::question(this, T("mb.remote.title"), T("mb.remote.newcode.confirm")) == QMessageBox::Yes) {
			RemoteServer::get().newCode();
			refresh();
		}
	});
	connect(&r, &RemoteServer::clientsChanged, this, &RemoteDialog::refresh);
	connect(&r, &RemoteServer::listeningChanged, this, &RemoteDialog::refresh);
	refresh();
}

void RemoteDialog::refresh()
{
	RemoteServer &r = RemoteServer::get();
	const bool on = r.isListening();
	const QStringList u = r.urls();
	qr->setVisible(on && !u.isEmpty());
	address->setVisible(on);
	if (on && !u.isEmpty()) {
		qr->setPixmap(qrPixmap(u.first(), 260));
		QString shown = u.first();
		shown.truncate(int(shown.indexOf(QLatin1Char('#'))));
		address->setText(T("mb.remote.address").arg(shown));
	}
	if (!r.lastError().isEmpty() && enable->isChecked())
		status->setText(T("mb.remote.err.listen").arg(r.lastError()));
	else if (on && u.isEmpty())
		status->setText(T("mb.remote.nonet"));
	else if (on)
		status->setText(T("mb.remote.clients").arg(r.clientCount()));
	else
		status->setText(T("mb.remote.off"));
}

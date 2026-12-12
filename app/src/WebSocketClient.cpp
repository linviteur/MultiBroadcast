// SPDX-License-Identifier: GPL-2.0-or-later
#include "WebSocketClient.hpp"

#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QSslSocket>
#include <QTcpSocket>

namespace {
constexpr int kOpContinuation = 0x0;
constexpr int kOpText = 0x1;
constexpr int kOpBinary = 0x2;
constexpr int kOpClose = 0x8;
constexpr int kOpPing = 0x9;
constexpr int kOpPong = 0xA;
constexpr qint64 kMaxMessage = 32ll * 1024 * 1024;
const char *kGuid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
} // namespace

WebSocketClient::WebSocketClient(QObject *parent) : QObject(parent)
{
	pingTimer.setInterval(20000);
	connect(&pingTimer, &QTimer::timeout, this, [this]() {
		if (state == State::Open)
			sendFrame(kOpPing, QByteArray("mb"));
	});
	timeoutTimer.setSingleShot(true);
	timeoutTimer.setInterval(15000);
	connect(&timeoutTimer, &QTimer::timeout, this, [this]() { fail(1006, QStringLiteral("connection timed out")); });
}

WebSocketClient::~WebSocketClient()
{
	if (socket) {
		socket->disconnect(this);
		socket->abort();
		delete socket;
	}
}

void WebSocketClient::open(const QUrl &u)
{
	if (socket) {
		socket->disconnect(this);
		socket->abort();
		socket->deleteLater();
	}
	url = u;
	buffer.clear();
	fragments.clear();
	fragmentOpcode = 0;
	closeCode = 1006;
	closeReason.clear();
	finished = false;
	state = State::Connecting;

	const bool secure = url.scheme() == QStringLiteral("wss");
	const quint16 port = quint16(url.port(secure ? 443 : 80));
	if (secure) {
		auto *ssl = new QSslSocket(this);
		socket = ssl;
		connect(ssl, &QSslSocket::encrypted, this, &WebSocketClient::onConnected);
		connect(ssl, &QSslSocket::sslErrors, this, [this](const QList<QSslError> &errors) {
			fail(1015, errors.isEmpty() ? QStringLiteral("TLS error") : errors.first().errorString());
		});
		ssl->connectToHostEncrypted(url.host(), port);
	} else {
		socket = new QTcpSocket(this);
		connect(socket, &QTcpSocket::connected, this, &WebSocketClient::onConnected);
		socket->connectToHost(url.host(), port);
	}
	connect(socket, &QTcpSocket::readyRead, this, &WebSocketClient::onReadyRead);
	connect(socket, &QTcpSocket::disconnected, this, &WebSocketClient::onDisconnected);
	connect(socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
		if (state == State::Connecting || state == State::Handshake)
			fail(1006, socket ? socket->errorString() : QStringLiteral("network error"));
		else
			onDisconnected();
	});
	timeoutTimer.start();
}

void WebSocketClient::onConnected()
{
	state = State::Handshake;
	QByteArray raw(16, Qt::Uninitialized);
	for (char &c : raw)
		c = char(QRandomGenerator::global()->bounded(256));
	key = raw.toBase64();

	QByteArray path = url.path(QUrl::FullyEncoded).toUtf8();
	if (path.isEmpty())
		path = "/";
	if (url.hasQuery())
		path += '?' + url.query(QUrl::FullyEncoded).toUtf8();
	QByteArray host = url.host().toUtf8();
	if (url.port() > 0)
		host += ':' + QByteArray::number(url.port());

	QByteArray req;
	req += "GET " + path + " HTTP/1.1\r\n";
	req += "Host: " + host + "\r\n";
	req += "Upgrade: websocket\r\nConnection: Upgrade\r\n";
	req += "Sec-WebSocket-Key: " + key + "\r\n";
	req += "Sec-WebSocket-Version: 13\r\n";
	req += "User-Agent: MultiBroadcast\r\n\r\n";
	socket->write(req);
}

void WebSocketClient::onReadyRead()
{
	if (!socket)
		return;
	buffer += socket->readAll();
	if (state == State::Handshake) {
		if (!parseHandshake())
			return;
	}
	if (state == State::Open || state == State::Closing)
		parseFrames();
}

bool WebSocketClient::parseHandshake()
{
	const int end = int(buffer.indexOf("\r\n\r\n"));
	if (end < 0) {
		if (buffer.size() > 64 * 1024)
			fail(1002, QStringLiteral("bad handshake"));
		return false;
	}
	const QByteArray head = buffer.left(end);
	buffer.remove(0, end + 4);
	const QList<QByteArray> lines = head.split('\n');
	const QByteArray status = lines.value(0).trimmed();
	if (!status.contains(" 101")) {
		// Not upgraded: the server explains why in the status line and body.
		fail(1002, QString::fromUtf8(status) + QStringLiteral(" ") + QString::fromUtf8(buffer.left(300)).simplified());
		return false;
	}
	const QByteArray expected =
		QCryptographicHash::hash(key + kGuid, QCryptographicHash::Sha1).toBase64();
	bool ok = false;
	for (const QByteArray &l : lines) {
		const int colon = int(l.indexOf(':'));
		if (colon < 0)
			continue;
		if (l.left(colon).trimmed().toLower() == "sec-websocket-accept")
			ok = l.mid(colon + 1).trimmed() == expected;
	}
	if (!ok) {
		fail(1002, QStringLiteral("bad handshake answer"));
		return false;
	}
	state = State::Open;
	timeoutTimer.stop();
	pingTimer.start();
	emit connected();
	return true;
}

void WebSocketClient::parseFrames()
{
	while (socket && buffer.size() >= 2) {
		const auto b0 = quint8(buffer[0]);
		const auto b1 = quint8(buffer[1]);
		const bool fin = b0 & 0x80;
		const int opcode = b0 & 0x0F;
		const bool masked = b1 & 0x80;
		qint64 len = b1 & 0x7F;
		int pos = 2;
		if (len == 126) {
			if (buffer.size() < 4)
				return;
			len = (qint64(quint8(buffer[2])) << 8) | quint8(buffer[3]);
			pos = 4;
		} else if (len == 127) {
			if (buffer.size() < 10)
				return;
			len = 0;
			for (int i = 0; i < 8; ++i)
				len = (len << 8) | quint8(buffer[2 + i]);
			pos = 10;
		}
		if (len < 0 || len > kMaxMessage) {
			fail(1009, QStringLiteral("message too big"));
			return;
		}
		QByteArray mask;
		if (masked) {
			if (buffer.size() < pos + 4)
				return;
			mask = buffer.mid(pos, 4);
			pos += 4;
		}
		if (buffer.size() < pos + len)
			return;
		QByteArray payload = buffer.mid(pos, int(len));
		buffer.remove(0, pos + int(len));
		if (masked)
			for (int i = 0; i < payload.size(); ++i)
				payload[i] = char(payload[i] ^ mask[i % 4]);

		switch (opcode) {
		case kOpPing:
			sendFrame(kOpPong, payload);
			break;
		case kOpPong:
			break;
		case kOpClose: {
			int code = 1005;
			QString reason;
			if (payload.size() >= 2) {
				code = (quint8(payload[0]) << 8) | quint8(payload[1]);
				reason = QString::fromUtf8(payload.mid(2));
			}
			closeCode = code;
			closeReason = reason;
			if (state != State::Closing)
				sendFrame(kOpClose, payload.left(2));
			finish(code, reason);
			return;
		}
		case kOpText:
		case kOpBinary:
		case kOpContinuation: {
			if (opcode != kOpContinuation) {
				fragments = payload;
				fragmentOpcode = opcode;
			} else {
				fragments += payload;
				if (fragments.size() > kMaxMessage) {
					fail(1009, QStringLiteral("message too big"));
					return;
				}
			}
			if (fin) {
				if (fragmentOpcode == kOpText)
					emit textMessage(QString::fromUtf8(fragments));
				fragments.clear();
			}
			break;
		}
		default:
			break;
		}
	}
}

void WebSocketClient::sendFrame(int opcode, const QByteArray &payload)
{
	if (!socket)
		return;
	QByteArray frame;
	frame.append(char(0x80 | opcode));
	const qint64 len = payload.size();
	if (len < 126) {
		frame.append(char(0x80 | len));
	} else if (len < 65536) {
		frame.append(char(0x80 | 126));
		frame.append(char((len >> 8) & 0xFF));
		frame.append(char(len & 0xFF));
	} else {
		frame.append(char(0x80 | 127));
		for (int i = 7; i >= 0; --i)
			frame.append(char((len >> (8 * i)) & 0xFF));
	}
	// Clients must mask what they send.
	char mask[4];
	for (char &c : mask)
		c = char(QRandomGenerator::global()->bounded(256));
	frame.append(mask, 4);
	QByteArray body = payload;
	for (int i = 0; i < body.size(); ++i)
		body[i] = char(body[i] ^ mask[i % 4]);
	frame.append(body);
	socket->write(frame);
}

void WebSocketClient::sendText(const QString &text)
{
	if (state == State::Open)
		sendFrame(kOpText, text.toUtf8());
}

void WebSocketClient::close(int code)
{
	if (state == State::Open) {
		state = State::Closing;
		QByteArray p;
		p.append(char((code >> 8) & 0xFF));
		p.append(char(code & 0xFF));
		sendFrame(kOpClose, p);
		if (socket)
			socket->flush();
	}
	finish(code, QString());
}

void WebSocketClient::onDisconnected()
{
	finish(closeCode, closeReason.isEmpty() ? QStringLiteral("connection lost") : closeReason);
}

void WebSocketClient::fail(int code, const QString &reason)
{
	closeCode = code;
	closeReason = reason;
	finish(code, reason);
}

void WebSocketClient::finish(int code, const QString &reason)
{
	pingTimer.stop();
	timeoutTimer.stop();
	state = State::Idle;
	if (socket) {
		QTcpSocket *s = socket;
		socket = nullptr;
		s->disconnect(this);
		s->disconnectFromHost();
		s->deleteLater();
	}
	if (finished)
		return;
	finished = true;
	emit closed(code, reason);
}

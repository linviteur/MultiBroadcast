// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

class QTcpSocket;

// Small WebSocket client (RFC 6455) on top of Qt's TCP/TLS sockets, enough
// to receive text messages from a chat service. ws:// and wss:// are supported.
class WebSocketClient : public QObject {
	Q_OBJECT

public:
	explicit WebSocketClient(QObject *parent = nullptr);
	~WebSocketClient() override;

	void open(const QUrl &url);
	void close(int code = 1000);
	bool isOpen() const { return state == State::Open; }
	void sendText(const QString &text);

signals:
	void connected();
	void textMessage(const QString &text);
	void closed(int code, const QString &reason); // always emitted once after open()

private:
	enum class State { Idle, Connecting, Handshake, Open, Closing };

	void onConnected();
	void onReadyRead();
	void onDisconnected();
	void fail(int code, const QString &reason);
	bool parseHandshake();
	void parseFrames();
	void sendFrame(int opcode, const QByteArray &payload);
	void finish(int code, const QString &reason);

	QPointer<QTcpSocket> socket;
	State state = State::Idle;
	QUrl url;
	QByteArray key;
	QByteArray buffer;
	QByteArray fragments;
	int fragmentOpcode = 0;
	QTimer pingTimer;
	QTimer timeoutTimer;
	bool finished = true;
	int closeCode = 1006;
	QString closeReason;
};

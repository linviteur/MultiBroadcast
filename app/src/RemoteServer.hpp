// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "Chat.hpp"

#include <QDialog>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QTimer>

#include <atomic>

class QLabel;
class QCheckBox;
class QTcpServer;
class QTcpSocket;

// Lets a tablet or phone on the same Wi-Fi control MultiBroadcast from a web
// page: mixer, soundboard, scenes, going live per platform, chat. Off by
// default; protected by a secret code shared through a QR code.
class RemoteServer : public QObject {
	Q_OBJECT
public:
	static RemoteServer &get();

	void start(); // starts listening if enabled in the settings
	void stop();

	static bool enabled();
	void setEnabled(bool on);
	bool isListening() const;
	quint16 port() const;
	QString lastError() const { return error; }

	// http://<address>:<port>/#<code>, one per network card.
	QStringList urls() const;
	void newCode(); // disconnects every device
	int clientCount() const;

signals:
	void clientsChanged();
	void listeningChanged();
	void audioTouched(); // internal: mic/desktop volume or mute changed

private:
	struct Client {
		QTcpSocket *socket = nullptr;
		QByteArray buffer;
		bool websocket = false;
		bool authed = false;
		QByteArray fragments;
	};

	RemoteServer() = default;
	static QString token();
	void listen();
	void onNewConnection();
	void onReadyRead(QTcpSocket *s);
	void handleHttp(Client &c);
	void handleFrames(Client &c);
	void handleMessage(Client &c, const QByteArray &text);
	void send(QTcpSocket *s, const QJsonObject &o);
	void sendFrame(QTcpSocket *s, quint8 opcode, const QByteArray &payload);
	void broadcast(const QJsonObject &o);
	void closeClient(QTcpSocket *s, int code);
	void serveFile(QTcpSocket *s, const QString &path);

	QJsonObject stateJson() const;
	QJsonObject chatJson(int seq, const ChatMessage &m) const;
	void scheduleState();
	void sendLevels();
	void attachMeters();
	void detachMeters();
	QJsonObject runCommand(const QJsonObject &cmd);

	QTcpServer *server = nullptr;
	QHash<QTcpSocket *, Client> clients;
	QHash<QString, int> badTries; // per address
	QTimer stateTimer;            // debounces state pushes
	QTimer tickTimer;             // 1 s: stats and timers
	QTimer levelTimer;            // ~15 per second: audio meters
	QString error;

	// Chat messages forwarded to tablets, by sequence number (for pinning).
	QVector<QPair<int, ChatMessage>> chatLog;
	int chatSeq = 0;

	obs_volmeter_t *meters[2] = {nullptr, nullptr}; // mic, desktop
	std::atomic<float> peaks[2] = {{-100.0f}, {-100.0f}};
	QVector<QMetaObject::Connection> hooks;
};

class RemoteDialog : public QDialog {
	Q_OBJECT
public:
	explicit RemoteDialog(QWidget *parent = nullptr);

private:
	void refresh();
	QCheckBox *enable;
	QLabel *qr;
	QLabel *address;
	QLabel *status;
};

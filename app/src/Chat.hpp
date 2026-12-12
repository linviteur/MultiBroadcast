// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QQueue>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QVector>

#include <obs.hpp>

class QNetworkAccessManager;
class QNetworkReply;
class WebSocketClient;

enum class ChatSource { YouTube, TikTok, Instagram, App };
enum class ChatKind { Message, Paid, Member, Gift, Follow, Share, Info };
enum class ChatStatus { NotSetUp, Off, Waiting, Connecting, Connected, Error };

struct ChatMessage {
	ChatSource source = ChatSource::App;
	ChatKind kind = ChatKind::Message;
	QString id;
	QString author;
	QString text;
	QString extra; // amount for paid messages, gift name...
	int count = 1; // gifts
	qint64 time = 0;
};

// Reads the public chat of your YouTube live (no login needed). Unofficial:
// it reads the same data as the chat you see on youtube.com.
class YouTubeChat : public QObject {
	Q_OBJECT
public:
	explicit YouTubeChat(QObject *parent = nullptr);
	void start();
	void stop();
	ChatStatus status() const { return st; }
	QString statusText() const { return stText; }

	// Helpers, public so they can be tested.
	static QString liveUrlFor(const QString &channel, QString *videoId);
	static QString findCanonicalVideo(const QString &html);
	static QString extractJsonObject(const QString &html, const QString &marker);
	static QString pickLiveChatContinuation(const QJsonObject &initialData);
	static QVector<ChatMessage> parseActions(const QJsonObject &liveChatContinuation, QString *nextContinuation,
						 int *timeoutMs);

signals:
	void message(const ChatMessage &m);
	void statusChanged();

private:
	void setStatus(ChatStatus s, const QString &text);
	void resolve();
	void openChat(const QString &videoId);
	void poll();
	void retryLater(int ms);
	QNetworkReply *get(const QString &url);

	QNetworkAccessManager *net;
	QTimer timer;
	bool running = false;
	QString videoId, apiKey, clientVersion, continuation;
	QSet<QString> seen;
	ChatStatus st = ChatStatus::Off;
	QString stText;
	int generation = 0; // ignore answers from an earlier start()
};

// Reads TikTok LIVE comments, gifts and follows through the Euler Stream
// service (needs your own Euler Stream API key). Unofficial.
class TikTokChat : public QObject {
	Q_OBJECT
public:
	explicit TikTokChat(QObject *parent = nullptr);
	void start();
	void stop();
	ChatStatus status() const { return st; }
	QString statusText() const { return stText; }

	// Turns one Euler message (type + data) into a chat line; false to skip it.
	static bool parseEvent(const QString &type, const QJsonObject &data, ChatMessage *out);

signals:
	void message(const ChatMessage &m);
	void statusChanged();

private:
	void setStatus(ChatStatus s, const QString &text);
	void onText(const QString &text);
	void onClosed(int code, const QString &reason);

	WebSocketClient *ws;
	QTimer retry;
	bool running = false;
	ChatStatus st = ChatStatus::Off;
	QString stText;
};

// Gathers every platform's chat, and drives the chat, pinned-comment and
// alert sources shown on stream.
class ChatHub : public QObject {
	Q_OBJECT
public:
	static ChatHub &get();
	void start(); // after the engine is up
	void stop();

	void connectAll();
	void disconnectAll();
	bool isRunning() const { return running; }

	ChatStatus status(ChatSource s) const;
	QString statusText(ChatSource s) const;
	const QVector<ChatMessage> &messages() const { return history; }

	void pin(const ChatMessage &m);
	void unpin();
	bool hasPinned() const { return pinnedSet; }
	ChatMessage pinned() const { return pinnedMsg; }

	void addTestMessages(); // shows what the overlays look like
	void refreshAll();      // fills newly added overlay sources

	// Settings
	static QString youtubeChannel();
	static QString tiktokUser();
	static QString eulerKey();
	static bool autoConnect();
	static int overlayLines();
	static bool alertOn(ChatKind k);

	static QString sourceName(ChatSource s);
	static QString lineFor(const ChatMessage &m, bool withPlatform);
	static QString alertTextFor(const ChatMessage &m);

	// Marks a text source as a chat overlay ("chat"), pinned comment ("pinned") or alert box ("alerts").
	static void makeOverlay(obs_source_t *source, const char *role);
	static QString overlayRole(obs_source_t *source);

signals:
	void messageAdded(const ChatMessage &m);
	void statusChanged();
	void pinnedChanged();
	void runningChanged(bool running);

private:
	ChatHub() = default;
	void add(const ChatMessage &m);
	void refreshOverlays();
	void showNextAlert();
	void setOverlayText(const char *role, const QString &text);

	YouTubeChat *youtube = nullptr;
	TikTokChat *tiktok = nullptr;
	bool running = false;
	QVector<ChatMessage> history;
	ChatMessage pinnedMsg;
	bool pinnedSet = false;
	QQueue<ChatMessage> alerts;
	QTimer alertTimer;
	QTimer stopLater;
	bool alertShowing = false;
};

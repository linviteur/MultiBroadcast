// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QAbstractNativeEventFilter>
#include <QHash>
#include <QKeySequence>
#include <QObject>
#include <QStringList>

// Keyboard shortcuts that work even when MultiBroadcast is not the active
// window (e.g. while you play a game). Windows only; elsewhere they do nothing.
class Hotkeys : public QObject, public QAbstractNativeEventFilter {
	Q_OBJECT
public:
	static Hotkeys &get();

	// Action ids: "golive", "record", "mute", "nextscene", "prevscene", "unpin"
	static QStringList actions();
	static QString actionLabel(const QString &action);
	static QKeySequence keyFor(const QString &action);
	static void setKeyFor(const QString &action, const QKeySequence &key);

	void start();
	void stop();
	// Registers every saved hotkey again. Returns the actions whose key is
	// already taken by another program.
	QStringList reload();

	bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

signals:
	void triggered(const QString &action);

private:
	Hotkeys() = default;
	void unregisterAll();
	QHash<int, QString> registered; // hotkey id -> action
	bool installed = false;
};

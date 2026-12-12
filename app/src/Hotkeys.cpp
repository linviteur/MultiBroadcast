// SPDX-License-Identifier: GPL-2.0-or-later
#include "Hotkeys.hpp"
#include "AppSettings.hpp"
#include "Lang.hpp"

#include <QCoreApplication>

#include <obs.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {
const int kBaseId = 0x4D42; // "MB"

#ifdef _WIN32
// Qt key -> Windows virtual key. Returns 0 for keys we do not support.
UINT virtualKey(int key)
{
	if ((key >= Qt::Key_A && key <= Qt::Key_Z) || (key >= Qt::Key_0 && key <= Qt::Key_9))
		return UINT(key); // same codes as ASCII
	if (key >= Qt::Key_F1 && key <= Qt::Key_F24)
		return UINT(VK_F1 + (key - Qt::Key_F1));
	switch (key) {
	case Qt::Key_Space:
		return VK_SPACE;
	case Qt::Key_Insert:
		return VK_INSERT;
	case Qt::Key_Delete:
		return VK_DELETE;
	case Qt::Key_Home:
		return VK_HOME;
	case Qt::Key_End:
		return VK_END;
	case Qt::Key_PageUp:
		return VK_PRIOR;
	case Qt::Key_PageDown:
		return VK_NEXT;
	case Qt::Key_Left:
		return VK_LEFT;
	case Qt::Key_Right:
		return VK_RIGHT;
	case Qt::Key_Up:
		return VK_UP;
	case Qt::Key_Down:
		return VK_DOWN;
	case Qt::Key_Pause:
		return VK_PAUSE;
	case Qt::Key_ScrollLock:
		return VK_SCROLL;
	default:
		return 0;
	}
}
#endif
} // namespace

Hotkeys &Hotkeys::get()
{
	static Hotkeys h;
	return h;
}

QStringList Hotkeys::actions()
{
	return {QStringLiteral("golive"),    QStringLiteral("record"),    QStringLiteral("mute"),
		QStringLiteral("nextscene"), QStringLiteral("prevscene"), QStringLiteral("unpin")};
}

QString Hotkeys::actionLabel(const QString &action)
{
	return T(("mb.hotkey." + action.toUtf8()).constData());
}

QKeySequence Hotkeys::keyFor(const QString &action)
{
	static const QHash<QString, QString> defaults = {
		{QStringLiteral("mute"), QStringLiteral("Ctrl+Alt+M")},
		{QStringLiteral("nextscene"), QStringLiteral("Ctrl+Alt+Right")},
		{QStringLiteral("prevscene"), QStringLiteral("Ctrl+Alt+Left")},
		{QStringLiteral("record"), QStringLiteral("Ctrl+Alt+R")},
	};
	const QString s =
		AppSettings::ini().value("hotkeys/" + action, defaults.value(action)).toString();
	return QKeySequence::fromString(s, QKeySequence::PortableText);
}

void Hotkeys::setKeyFor(const QString &action, const QKeySequence &key)
{
	AppSettings::ini().setValue("hotkeys/" + action, key.toString(QKeySequence::PortableText));
}

void Hotkeys::start()
{
	if (!installed) {
		QCoreApplication::instance()->installNativeEventFilter(this);
		installed = true;
	}
	const QStringList taken = reload();
	if (!taken.isEmpty())
		blog(LOG_WARNING, "[MultiBroadcast] Hotkeys already used by another program: %s",
		     taken.join(QStringLiteral(", ")).toUtf8().constData());
}

void Hotkeys::stop()
{
	unregisterAll();
	if (installed && QCoreApplication::instance()) {
		QCoreApplication::instance()->removeNativeEventFilter(this);
		installed = false;
	}
}

void Hotkeys::unregisterAll()
{
#ifdef _WIN32
	for (auto it = registered.begin(); it != registered.end(); ++it)
		UnregisterHotKey(nullptr, it.key());
#endif
	registered.clear();
}

QStringList Hotkeys::reload()
{
	unregisterAll();
	QStringList taken;
#ifdef _WIN32
	const QStringList list = actions();
	for (int i = 0; i < list.size(); ++i) {
		const QKeySequence seq = keyFor(list[i]);
		if (seq.isEmpty())
			continue;
		const QKeyCombination combo = seq[0];
		const UINT vk = virtualKey(combo.key());
		if (!vk)
			continue;
		UINT mods = MOD_NOREPEAT;
		const Qt::KeyboardModifiers m = combo.keyboardModifiers();
		if (m & Qt::ControlModifier)
			mods |= MOD_CONTROL;
		if (m & Qt::AltModifier)
			mods |= MOD_ALT;
		if (m & Qt::ShiftModifier)
			mods |= MOD_SHIFT;
		if (m & Qt::MetaModifier)
			mods |= MOD_WIN;
		const int id = kBaseId + i;
		if (RegisterHotKey(nullptr, id, mods, vk))
			registered.insert(id, list[i]);
		else
			taken << list[i];
	}
#endif
	return taken;
}

bool Hotkeys::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result)
{
#ifdef _WIN32
	if (eventType == "windows_generic_MSG") {
		const MSG *msg = static_cast<const MSG *>(message);
		if (msg->message == WM_HOTKEY && registered.contains(int(msg->wParam))) {
			const QString action = registered.value(int(msg->wParam));
			// Run it after the native event, from the Qt event loop.
			QMetaObject::invokeMethod(this, [this, action]() { emit triggered(action); }, Qt::QueuedConnection);
			if (result)
				*result = 0;
			return true;
		}
	}
#else
	(void)eventType;
	(void)message;
	(void)result;
#endif
	return false;
}

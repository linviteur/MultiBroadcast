// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QSettings>
#include <QString>
#include <QSize>

// All user settings live in %APPDATA%\MultiBroadcast\settings.ini.
// Stream keys are NOT stored in clear text there: see SecureStore.
class AppSettings {
public:
	static QString dataDir();   // %APPDATA%\MultiBroadcast
	static QString logsDir();   // %APPDATA%\MultiBroadcast\logs
	static QString scenesFile(); // %APPDATA%\MultiBroadcast\scenes.json
	static QSettings &ini();

	static QString language();
	static void setLanguage(const QString &code);

	static QSize hResolution();
	static QSize vResolution();
	static int fps();

	static QString encoder(); // "auto" or an OBS encoder id
	static int hBitrate();
	static int vBitrate();
	static int audioBitrate();

	static QString recFolder();
	static QString recFormat();  // "mkv" or "mp4"
	static QString recLayouts(); // "h", "v" or "both"

	static bool countdown();

	static QSize parseSize(const QString &s, QSize fallback);
};

// Encrypts secrets with Windows DPAPI (tied to your Windows account).
class SecureStore {
public:
	static void setSecret(const QString &name, const QString &value);
	static QString secret(const QString &name);
	static void removeSecret(const QString &name);
};

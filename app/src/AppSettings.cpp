// SPDX-License-Identifier: GPL-2.0-or-later
#include "AppSettings.hpp"

#include <QDir>
#include <QStandardPaths>

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
#endif

QString AppSettings::dataDir()
{
	QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
#ifdef _WIN32
	// GenericDataLocation is %LOCALAPPDATA% on Windows; we prefer roaming %APPDATA%.
	QString appdata = qEnvironmentVariable("APPDATA");
	if (!appdata.isEmpty())
		base = appdata;
#endif
	QString dir = QDir(base).filePath(QStringLiteral("MultiBroadcast"));
	QDir().mkpath(dir);
	return dir;
}

QString AppSettings::logsDir()
{
	QString dir = QDir(dataDir()).filePath(QStringLiteral("logs"));
	QDir().mkpath(dir);
	return dir;
}

QString AppSettings::scenesFile()
{
	return QDir(dataDir()).filePath(QStringLiteral("scenes.json"));
}

QSettings &AppSettings::ini()
{
	static QSettings s(QDir(dataDir()).filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
	return s;
}

QString AppSettings::language()
{
	return ini().value("general/language", QString()).toString();
}

void AppSettings::setLanguage(const QString &code)
{
	ini().setValue("general/language", code);
	ini().sync();
}

QSize AppSettings::parseSize(const QString &s, QSize fallback)
{
	const QStringList parts = s.split(QLatin1Char('x'));
	if (parts.size() != 2)
		return fallback;
	bool ok1 = false, ok2 = false;
	int w = parts[0].toInt(&ok1), h = parts[1].toInt(&ok2);
	if (!ok1 || !ok2 || w < 64 || h < 64 || w > 4096 || h > 4096)
		return fallback;
	return QSize(w & ~1, h & ~1);
}

QSize AppSettings::hResolution()
{
	return parseSize(ini().value("video/hres", "1920x1080").toString(), QSize(1920, 1080));
}

QSize AppSettings::vResolution()
{
	return parseSize(ini().value("video/vres", "1080x1920").toString(), QSize(1080, 1920));
}

int AppSettings::fps()
{
	int f = ini().value("video/fps", 30).toInt();
	return f == 60 ? 60 : 30;
}

QString AppSettings::encoder()
{
	return ini().value("output/encoder", "auto").toString();
}

int AppSettings::hBitrate()
{
	return qBound(500, ini().value("output/hbitrate", 6000).toInt(), 50000);
}

int AppSettings::vBitrate()
{
	return qBound(500, ini().value("output/vbitrate", 4500).toInt(), 50000);
}

int AppSettings::audioBitrate()
{
	return qBound(64, ini().value("output/abitrate", 160).toInt(), 320);
}

QString AppSettings::recFolder()
{
	QString def = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
	if (def.isEmpty())
		def = QDir::homePath();
	return ini().value("record/folder", def).toString();
}

QString AppSettings::recFormat()
{
	QString f = ini().value("record/format", "mkv").toString();
	return f == QStringLiteral("mp4") ? f : QStringLiteral("mkv");
}

QString AppSettings::recLayouts()
{
	QString l = ini().value("record/layouts", "h").toString();
	if (l != QStringLiteral("v") && l != QStringLiteral("both"))
		l = QStringLiteral("h");
	return l;
}

bool AppSettings::countdown()
{
	return ini().value("general/countdown", true).toBool();
}

/* ------------------------------------------------------------------------- */

void SecureStore::setSecret(const QString &name, const QString &value)
{
	const QString iniKey = QStringLiteral("secrets/") + name;
	if (value.isEmpty()) {
		removeSecret(name);
		return;
	}
	QByteArray plain = value.toUtf8();
#ifdef _WIN32
	DATA_BLOB in;
	in.pbData = reinterpret_cast<BYTE *>(plain.data());
	in.cbData = DWORD(plain.size());
	DATA_BLOB out = {};
	if (CryptProtectData(&in, L"MultiBroadcast", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
		QByteArray enc(reinterpret_cast<const char *>(out.pbData), int(out.cbData));
		LocalFree(out.pbData);
		AppSettings::ini().setValue(iniKey, QString::fromLatin1(enc.toBase64()));
	}
#else
	// Development builds on other systems: obfuscated only.
	AppSettings::ini().setValue(iniKey, QString::fromLatin1(plain.toBase64()));
#endif
	AppSettings::ini().sync();
}

QString SecureStore::secret(const QString &name)
{
	const QString stored = AppSettings::ini().value(QStringLiteral("secrets/") + name).toString();
	if (stored.isEmpty())
		return QString();
	QByteArray enc = QByteArray::fromBase64(stored.toLatin1());
#ifdef _WIN32
	DATA_BLOB in;
	in.pbData = reinterpret_cast<BYTE *>(enc.data());
	in.cbData = DWORD(enc.size());
	DATA_BLOB out = {};
	if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out))
		return QString();
	QString result = QString::fromUtf8(reinterpret_cast<const char *>(out.pbData), int(out.cbData));
	SecureZeroMemory(out.pbData, out.cbData);
	LocalFree(out.pbData);
	return result;
#else
	return QString::fromUtf8(enc);
#endif
}

void SecureStore::removeSecret(const QString &name)
{
	AppSettings::ini().remove(QStringLiteral("secrets/") + name);
	AppSettings::ini().sync();
}

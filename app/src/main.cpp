// SPDX-License-Identifier: GPL-2.0-or-later
#include "AppSettings.hpp"
#include "Engine.hpp"
#include "Health.hpp"
#include "Ducking.hpp"
#include "Timers.hpp"
#include "Chat.hpp"
#include "Hotkeys.hpp"
#include "RemoteServer.hpp"
#include "Soundboard.hpp"
#include "Updates.hpp"
#include "Lang.hpp"
#include "MainWindow.hpp"
#include "SceneModel.hpp"
#include "StreamManager.hpp"
#include "Theme.hpp"

#include <QApplication>
#include <QDateTime>
#include <QTime>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QMessageBox>
#include <QProcess>

#include <cstdarg>
#include <cstdio>
#include <mutex>

#include <util/base.h>

#ifdef _WIN32
#include <windows.h>
#endif

#ifndef MB_VERSION
#define MB_VERSION "dev"
#endif

namespace {

FILE *g_logFile = nullptr;
std::mutex g_logMutex;

void logHandler(int level, const char *format, va_list args, void *)
{
	char buffer[8192];
	vsnprintf(buffer, sizeof(buffer), format, args);

	const char *prefix = level <= LOG_ERROR ? "error: " : level <= LOG_WARNING ? "warning: " : "";
	const QByteArray time = QTime::currentTime().toString(QStringLiteral("HH:mm:ss.zzz")).toUtf8();

	std::lock_guard<std::mutex> lock(g_logMutex);
	if (g_logFile) {
		fprintf(g_logFile, "%s: %s%s\n", time.constData(), prefix, buffer);
		fflush(g_logFile);
	}
#ifdef _WIN32
	OutputDebugStringA(buffer);
	OutputDebugStringA("\n");
#else
	fprintf(stderr, "%s%s\n", prefix, buffer);
#endif
}

void openLogFile()
{
	QDir dir(AppSettings::logsDir());
	// Keep the 10 most recent log files.
	const QStringList old = dir.entryList({QStringLiteral("*.txt")}, QDir::Files, QDir::Time);
	for (int i = 9; i < old.size(); ++i)
		dir.remove(old[i]);

	const QString name = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH-mm-ss")) +
			     QStringLiteral(".txt");
	const QString path = dir.filePath(name);
#ifdef _WIN32
	g_logFile = _wfopen(reinterpret_cast<const wchar_t *>(path.utf16()), L"w");
#else
	g_logFile = fopen(path.toUtf8().constData(), "w");
#endif
	base_set_log_handler(logHandler, nullptr);
}

void setWorkingDirectoryToExe()
{
#ifdef _WIN32
	// The OBS engine finds its plugins and data relative to the program folder.
	wchar_t path[MAX_PATH];
	DWORD len = GetModuleFileNameW(nullptr, path, MAX_PATH);
	if (len > 0 && len < MAX_PATH) {
		for (DWORD i = len; i > 0; --i) {
			if (path[i - 1] == L'\\' || path[i - 1] == L'/') {
				path[i - 1] = 0;
				break;
			}
		}
		SetCurrentDirectoryW(path);
	}
#endif
}

} // namespace

int main(int argc, char *argv[])
{
	setWorkingDirectoryToExe();

	QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
	QApplication app(argc, argv);
	QApplication::setApplicationName(QStringLiteral("MultiBroadcast"));
	QApplication::setOrganizationName(QStringLiteral("MultiBroadcast"));
	QApplication::setApplicationVersion(QStringLiteral(MB_VERSION));

	openLogFile();
	blog(LOG_INFO, "[MultiBroadcast] Version %s", MB_VERSION);

	// Language: saved choice, otherwise French if Windows is in French.
	QString lang = AppSettings::language();
	if (lang.isEmpty()) {
		lang = QLocale::system().language() == QLocale::French ? QStringLiteral("fr") : QStringLiteral("en");
		AppSettings::setLanguage(lang);
	}
	Lang::setLanguage(lang);
	app.installTranslator(Lang::translator());
	Theme::apply(app);

	QString error;
	if (!Engine::get().startup(&error)) {
		blog(LOG_ERROR, "[MultiBroadcast] Engine start-up failed: %s", error.toUtf8().constData());
		QMessageBox::critical(nullptr, QStringLiteral("MultiBroadcast"), T("mb.err.startup").arg(error));
		Engine::get().shutdown();
		return 1;
	}

	SceneModel::get().load();
	StreamManager::get().load();
	HealthMonitor::get().start();
	Ducker::get().start();
	TimerService::get().start();
	ChatHub::get().start();
	Hotkeys::get().start();
	UpdateChecker::get().start();
	Soundboard::get().start();
	RemoteServer::get().start();

	int ret = 0;
	bool restart = false;
	{
		MainWindow window;
		window.show();
		ret = app.exec();
		restart = window.restartRequested();
	}

	HealthMonitor::get().stop();
	Ducker::get().stop();
	TimerService::get().stop();
	RemoteServer::get().stop();
	Soundboard::get().stop();
	ChatHub::get().stop();
	Hotkeys::get().stop();
	UpdateChecker::get().stop();
	StreamManager::get().releaseAll();
	SceneModel::get().save();
	SceneModel::get().clear();
	Engine::get().shutdown();

	{
		std::lock_guard<std::mutex> lock(g_logMutex);
		if (g_logFile) {
			fclose(g_logFile);
			g_logFile = nullptr;
		}
	}

	if (restart)
		QProcess::startDetached(QCoreApplication::applicationFilePath(), {});
	return ret;
}

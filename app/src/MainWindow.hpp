// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "Engine.hpp"

#include <QMainWindow>

#include <util/platform.h>

class AudioMixer;
struct SessionStats;
class DestinationsPanel;
class PreviewWidget;
class QLabel;
class QListWidget;
class QPushButton;
class QTimer;

class MainWindow : public QMainWindow {
	Q_OBJECT

public:
	MainWindow();
	~MainWindow() override;

	bool restartRequested() const { return restart; }

protected:
	void closeEvent(QCloseEvent *e) override;

private:
	QWidget *buildTopBar();
	QWidget *buildLeftColumn();
	QWidget *buildCenter();
	QWidget *buildRightColumn();
	void buildStatusBar();
	void buildShortcuts();
	void onHotkey(const QString &action);

	PreviewWidget *preview(Layout l) const { return previews[int(l)]; }
	PreviewWidget *activePreview() const { return preview(activeLayout); }
	void setActiveLayout(Layout l);

	void refreshScenes();
	void refreshSources();
	void syncSourceSelection(obs_source_t *source);
	obs_source_t *selectedSource() const;

	void addSource(int kind);
	void addExistingSource(obs_source_t *source);
	void removeSource(obs_source_t *source);
	void openProperties(obs_source_t *source);
	void openTransform(obs_source_t *source);
	void showSourceMenu(obs_source_t *source, const QPoint &pos);

	void onGoLive();
	void startLiveNow();
	void onRecord();
	void onTest();
	void finishTest();
	void showTestReport(const SessionStats &s);
	void offerFirstCheck();
	void updateLiveUi();
	void updateStatus();
	void openSettings();
	void exportSetup();
	void importSetup();
	void markDirty();

	PreviewWidget *previews[kLayoutCount] = {};
	Layout activeLayout = Layout::Horizontal;
	QListWidget *sceneList = nullptr;
	QListWidget *sourceList = nullptr;
	QLabel *sourcesTitle = nullptr;
	QPushButton *liveBtn = nullptr;
	QPushButton *recBtn = nullptr;
	QPushButton *testBtn = nullptr;
	QLabel *liveTime = nullptr;
	QLabel *cpuLabel = nullptr;
	QLabel *fpsLabel = nullptr;
	QLabel *droppedLabel = nullptr;
	QLabel *encoderLabel = nullptr;
	AudioMixer *mixer = nullptr;
	DestinationsPanel *destPanel = nullptr;
	QTimer *statusTimer = nullptr;
	QTimer *saveTimer = nullptr;
	QTimer *countdownTimer = nullptr;
	int countdownValue = 0;
	os_cpu_usage_info_t *cpuInfo = nullptr;
	bool restart = false;
	bool refreshingSources = false;
};

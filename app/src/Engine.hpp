// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QSize>
#include <QString>
#include <QStringList>

#include <obs.hpp>

// The two layouts that are composed at the same time.
enum class Layout { Horizontal = 0, Vertical = 1 };
constexpr int kLayoutCount = 2;

// Wraps the OBS engine (libobs): start-up, the two canvases (16:9 main canvas
// and 9:16 vertical canvas), global audio devices and scene transitions.
class Engine : public QObject {
	Q_OBJECT

public:
	static Engine &get();

	bool startup(QString *error);
	void shutdown();
	bool isStarted() const { return started; }

	// Applies resolutions / FPS from AppSettings. Fails while outputs are active.
	bool resetVideo(QString *error);

	obs_canvas_t *canvas(Layout l) const;
	QSize canvasSize(Layout l) const;

	// Global audio (not part of scenes, always mixed into every output).
	obs_source_t *desktopAudio() const { return desktop; }
	obs_source_t *micAudio() const { return mic; }
	bool noiseSuppression() const;
	void setNoiseSuppression(bool on);
	void loadAudio(obs_data_t *data); // from saved collection (may be null)
	obs_data_t *saveAudio() const;     // caller releases

	// Transitions: one per layout, so both layouts switch together.
	obs_source_t *transition(Layout l) const { return transitions[int(l)]; }
	void setTransitionType(const QString &id); // fade_transition, cut_transition, slide_transition
	QString transitionType() const { return transitionId; }
	int transitionDuration() const { return transitionMs; }
	void setTransitionDuration(int ms) { transitionMs = ms; }

	// Encoders that exist on this PC, best first. Pairs of (id, display name).
	QList<QPair<QString, QString>> availableVideoEncoders() const;
	QString pickVideoEncoder() const; // honors AppSettings::encoder()
	static bool isHardwareEncoder(const QString &id);

	// True if a filter or input of this type is available (plugins may be missing).
	static bool hasSourceType(const char *id);

signals:
	void videoReset();

private:
	Engine() = default;
	void createAudioSources(obs_data_t *data);
	void createTransitions();
	void loadExtraPlugins();

	bool started = false;
	OBSCanvasAutoRelease mainCanvas;
	OBSCanvasAutoRelease verticalCanvas;
	OBSSourceAutoRelease desktop;
	OBSSourceAutoRelease mic;
	OBSSourceAutoRelease transitions[kLayoutCount];
	QString transitionId = QStringLiteral("fade_transition");
	int transitionMs = 400;
};

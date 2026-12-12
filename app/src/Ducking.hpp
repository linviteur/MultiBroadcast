// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QTimer>

#include <obs.hpp>

#include <atomic>

// Lowers the desktop sound (music, game) while the microphone hears you talk,
// then brings it back up smoothly. Uses a gain filter on the desktop audio so
// the volume slider set by the user is left alone.
class Ducker : public QObject {
	Q_OBJECT

public:
	static Ducker &get();
	void start();
	void stop();

	bool enabled() const;
	void setEnabled(bool on);
	int amountDb() const; // how much quieter, e.g. 15 means -15 dB
	void setAmountDb(int db);

private:
	Ducker() = default;
	void tick();
	void attach(obs_source_t *mic);
	void detach();
	void applyGain(double db);
	static void levelCallback(void *param, const float magnitude[MAX_AUDIO_CHANNELS],
				  const float peak[MAX_AUDIO_CHANNELS], const float inputPeak[MAX_AUDIO_CHANNELS]);

	QTimer timer;
	obs_volmeter_t *meter = nullptr;
	obs_source_t *attachedMic = nullptr; // weak: only compared, never used
	std::atomic<float> micPeakDb{-100.0f};
	double currentDb = 0.0;
	double appliedDb = 0.0;
	qint64 holdUntil = 0;
};

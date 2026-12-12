// SPDX-License-Identifier: GPL-2.0-or-later
#include "Ducking.hpp"
#include "AppSettings.hpp"
#include "Engine.hpp"

#include <QDateTime>

#include <algorithm>
#include <cmath>

namespace {
const char *kFilterName = "MB Ducking";
constexpr float kSpeakingDb = -38.0f; // the mic is louder than this: you are talking
constexpr qint64 kHoldMs = 700;       // keep the music low a moment after you stop
constexpr double kDownPerTick = 4.0;  // dB per 50 ms: quick to go down
constexpr double kUpPerTick = 0.75;   // dB per 50 ms: gentle to come back
} // namespace

Ducker &Ducker::get()
{
	static Ducker d;
	return d;
}

void Ducker::start()
{
	// A saved setup may still hold a lowered level: start from normal.
	currentDb = 0.0;
	applyGain(0.0);
	timer.setInterval(50);
	connect(&timer, &QTimer::timeout, this, &Ducker::tick, Qt::UniqueConnection);
	timer.start();
}

void Ducker::stop()
{
	timer.stop();
	detach();
}

bool Ducker::enabled() const
{
	return AppSettings::ini().value("audio/ducking", false).toBool();
}

void Ducker::setEnabled(bool on)
{
	AppSettings::ini().setValue("audio/ducking", on);
	if (!on) {
		currentDb = 0.0;
		applyGain(0.0);
	}
}

int Ducker::amountDb() const
{
	return std::clamp(AppSettings::ini().value("audio/ducking_db", 15).toInt(), 3, 40);
}

void Ducker::setAmountDb(int db)
{
	AppSettings::ini().setValue("audio/ducking_db", std::clamp(db, 3, 40));
}

void Ducker::levelCallback(void *param, const float[MAX_AUDIO_CHANNELS], const float peak[MAX_AUDIO_CHANNELS],
			   const float[MAX_AUDIO_CHANNELS])
{
	auto *self = static_cast<Ducker *>(param);
	float best = -100.0f;
	for (int i = 0; i < MAX_AUDIO_CHANNELS; ++i)
		if (std::isfinite(peak[i]))
			best = std::max(best, peak[i]);
	self->micPeakDb.store(best);
}

void Ducker::attach(obs_source_t *mic)
{
	detach();
	if (!mic)
		return;
	meter = obs_volmeter_create(OBS_FADER_LOG);
	obs_volmeter_attach_source(meter, mic);
	obs_volmeter_add_callback(meter, levelCallback, this);
	attachedMic = mic;
}

void Ducker::detach()
{
	if (meter) {
		obs_volmeter_remove_callback(meter, levelCallback, this);
		obs_volmeter_destroy(meter);
		meter = nullptr;
	}
	attachedMic = nullptr;
	micPeakDb.store(-100.0f);
}

void Ducker::applyGain(double db)
{
	obs_source_t *desktop = Engine::get().desktopAudio();
	if (!desktop)
		return;
	OBSSourceAutoRelease f = obs_source_get_filter_by_name(desktop, kFilterName);
	if (!f) {
		if (std::fabs(db) < 0.01)
			return; // nothing to lower: no filter needed yet
		OBSDataAutoRelease s = obs_data_create();
		obs_data_set_double(s, "db", db);
		f = obs_source_create_private("gain_filter", kFilterName, s);
		if (!f)
			return;
		obs_source_filter_add(desktop, f);
	} else {
		OBSDataAutoRelease s = obs_data_create();
		obs_data_set_double(s, "db", db);
		obs_source_update(f, s);
	}
	appliedDb = db;
}

void Ducker::tick()
{
	if (!enabled()) {
		if (meter)
			detach();
		if (std::fabs(appliedDb) > 0.01)
			applyGain(0.0);
		return;
	}
	obs_source_t *mic = Engine::get().micAudio();
	if (mic != attachedMic)
		attach(mic);

	const qint64 now = QDateTime::currentMSecsSinceEpoch();
	const bool muted = mic && obs_source_muted(mic);
	if (!muted && micPeakDb.load() > kSpeakingDb)
		holdUntil = now + kHoldMs;
	const double target = now < holdUntil ? -double(amountDb()) : 0.0;

	if (currentDb > target)
		currentDb = std::max(target, currentDb - kDownPerTick);
	else if (currentDb < target)
		currentDb = std::min(target, currentDb + kUpPerTick);

	if (std::fabs(currentDb - appliedDb) >= 0.25 || (target == 0.0 && currentDb == 0.0 && appliedDb != 0.0))
		applyGain(currentDb);
}

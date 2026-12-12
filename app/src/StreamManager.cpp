// SPDX-License-Identifier: GPL-2.0-or-later
#include "StreamManager.hpp"
#include "AppSettings.hpp"
#include "Lang.hpp"

#include <QDateTime>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

namespace {

QString errorText(int code, const QString &lastError)
{
	QString msg;
	switch (code) {
	case OBS_OUTPUT_BAD_PATH:
		msg = T("mb.err.badpath");
		break;
	case OBS_OUTPUT_CONNECT_FAILED:
		msg = T("mb.err.connect");
		break;
	case OBS_OUTPUT_INVALID_STREAM:
		msg = T("mb.err.invalid");
		break;
	case OBS_OUTPUT_DISCONNECTED:
		msg = T("mb.err.disconnected");
		break;
	case OBS_OUTPUT_UNSUPPORTED:
		msg = T("mb.err.unsupported");
		break;
	case OBS_OUTPUT_NO_SPACE:
		msg = T("mb.err.nospace");
		break;
	case OBS_OUTPUT_ENCODE_ERROR:
		msg = T("mb.err.encode");
		break;
	default:
		msg = T("mb.err.generic");
		break;
	}
	if (!lastError.isEmpty())
		msg += QStringLiteral("\n(") + lastError + QStringLiteral(")");
	return msg;
}

obs_data_t *videoEncoderSettings(const QString &id, int kbps)
{
	obs_data_t *s = obs_data_create();
	obs_data_set_string(s, "rate_control", "CBR");
	obs_data_set_int(s, "bitrate", kbps);
	obs_data_set_int(s, "keyint_sec", 2); // all three platforms want 2 seconds
	obs_data_set_string(s, "profile", "high");
	if (id == QStringLiteral("obs_x264")) {
		obs_data_set_string(s, "preset", "veryfast");
	} else if (id.contains(QStringLiteral("amf"))) {
		obs_data_set_string(s, "preset", "quality");
	} else if (id.contains(QStringLiteral("nvenc"))) {
		obs_data_set_string(s, "preset", "p5");
	}
	return s;
}

} // namespace

StreamManager &StreamManager::get()
{
	static StreamManager mgr;
	return mgr;
}

StreamManager::StreamManager()
{
	statsTimer.setInterval(1000);
	connect(&statsTimer, &QTimer::timeout, this, &StreamManager::updateStats);
}

/* ------------------------------------------------------------------------- */
/* Platforms                                                                 */

QString StreamManager::platformKey(Platform p)
{
	switch (p) {
	case Platform::YouTube:
		return QStringLiteral("youtube");
	case Platform::YouTubeVertical:
		return QStringLiteral("youtube_vertical");
	case Platform::TikTok:
		return QStringLiteral("tiktok");
	case Platform::Instagram:
		return QStringLiteral("instagram");
	case Platform::Custom:
		return QStringLiteral("custom");
	}
	return QStringLiteral("custom");
}

Platform StreamManager::platformFromKey(const QString &key)
{
	for (Platform p : {Platform::YouTube, Platform::YouTubeVertical, Platform::TikTok, Platform::Instagram})
		if (platformKey(p) == key)
			return p;
	return Platform::Custom;
}

QString StreamManager::platformName(Platform p)
{
	return T(("mb.dest." + platformKey(p)).toUtf8().constData());
}

QString StreamManager::defaultServer(Platform p)
{
	switch (p) {
	case Platform::YouTube:
	case Platform::YouTubeVertical:
		return QStringLiteral("rtmps://a.rtmps.youtube.com:443/live2");
	default:
		return QString();
	}
}

Layout StreamManager::defaultLayout(Platform p)
{
	switch (p) {
	case Platform::YouTubeVertical:
	case Platform::TikTok:
	case Platform::Instagram:
		return Layout::Vertical;
	default:
		return Layout::Horizontal;
	}
}

bool StreamManager::keyChangesEachLive(Platform p)
{
	return p == Platform::Instagram || p == Platform::TikTok;
}

QString StreamManager::stateText(DestState s)
{
	switch (s) {
	case DestState::Off:
		return T("mb.dest.state.off");
	case DestState::Ready:
		return T("mb.dest.state.ready");
	case DestState::NoKey:
		return T("mb.dest.state.nokey");
	case DestState::Connecting:
		return T("mb.dest.state.connecting");
	case DestState::Live:
		return T("mb.dest.state.live");
	case DestState::Reconnecting:
		return T("mb.dest.state.reconnecting");
	case DestState::Error:
		return T("mb.dest.state.error");
	}
	return QString();
}

/* ------------------------------------------------------------------------- */
/* Saving                                                                    */

void StreamManager::load()
{
	dests.clear();
	const QByteArray json = AppSettings::ini().value("destinations/list").toByteArray();
	const QJsonArray arr = QJsonDocument::fromJson(json).array();
	for (const QJsonValue &v : arr) {
		const QJsonObject o = v.toObject();
		auto d = std::make_unique<Destination>();
		d->id = o.value("id").toString();
		if (d->id.isEmpty())
			continue;
		d->platform = platformFromKey(o.value("platform").toString());
		d->name = o.value("name").toString();
		d->enabled = o.value("enabled").toBool(true);
		d->layout = o.value("layout").toString() == QStringLiteral("v") ? Layout::Vertical : Layout::Horizontal;
		d->server = o.value("server").toString();
		dests.push_back(std::move(d));
	}

	if (dests.empty() && !AppSettings::ini().value("destinations/initialized", false).toBool()) {
		// First run: one entry per main platform, turned off until a key is added.
		for (Platform p : {Platform::YouTube, Platform::TikTok, Platform::Instagram}) {
			Destination *d = add(p);
			d->enabled = false;
		}
		AppSettings::ini().setValue("destinations/initialized", true);
	}
	refreshIdleStates();
	save();
	emit destinationsChanged();
}

void StreamManager::save() const
{
	QJsonArray arr;
	for (const auto &d : dests) {
		QJsonObject o;
		o["id"] = d->id;
		o["platform"] = platformKey(d->platform);
		o["name"] = d->name;
		o["enabled"] = d->enabled;
		o["layout"] = d->layout == Layout::Vertical ? QStringLiteral("v") : QStringLiteral("h");
		o["server"] = d->server;
		arr.append(o);
	}
	AppSettings::ini().setValue("destinations/list", QJsonDocument(arr).toJson(QJsonDocument::Compact));
	AppSettings::ini().sync();
}

Destination *StreamManager::find(const QString &id) const
{
	for (const auto &d : dests)
		if (d->id == id)
			return d.get();
	return nullptr;
}

Destination *StreamManager::add(Platform p)
{
	auto d = std::make_unique<Destination>();
	d->id = QUuid::createUuid().toString(QUuid::WithoutBraces);
	d->platform = p;
	d->name = platformName(p);
	d->layout = defaultLayout(p);
	d->server = defaultServer(p);
	Destination *raw = d.get();
	dests.push_back(std::move(d));
	refreshIdleStates();
	save();
	emit destinationsChanged();
	return raw;
}

void StreamManager::remove(const QString &id)
{
	for (auto it = dests.begin(); it != dests.end(); ++it) {
		if ((*it)->id == id) {
			stopOutput(it->get());
			SecureStore::removeSecret(QStringLiteral("key_") + id);
			dests.erase(it);
			break;
		}
	}
	save();
	emit destinationsChanged();
}

void StreamManager::setEnabled(const QString &id, bool on)
{
	Destination *d = find(id);
	if (!d)
		return;
	d->enabled = on;
	save();
	if (live) {
		// Turning a platform on/off during a live starts/stops just that one.
		if (on) {
			QString err;
			if (!startOutput(d, &err))
				setState(d, DestState::Error, err);
		} else {
			stopOutput(d);
		}
	}
	refreshIdleStates();
	emit destinationStateChanged(id);
}

void StreamManager::changed(const QString &id)
{
	save();
	refreshIdleStates();
	emit destinationStateChanged(id);
	emit destinationsChanged();
}

QString StreamManager::key(const QString &id) const
{
	return SecureStore::secret(QStringLiteral("key_") + id);
}

void StreamManager::setKey(const QString &id, const QString &k)
{
	SecureStore::setSecret(QStringLiteral("key_") + id, k.trimmed());
	refreshIdleStates();
	emit destinationStateChanged(id);
}

void StreamManager::refreshIdleStates()
{
	for (const auto &d : dests) {
		if (d->output && obs_output_active(d->output))
			continue;
		if (d->state == DestState::Error && d->enabled)
			continue;
		if (!d->enabled)
			d->state = DestState::Off;
		else if (key(d->id).isEmpty() || d->server.trimmed().isEmpty())
			d->state = DestState::NoKey;
		else
			d->state = DestState::Ready;
	}
}

void StreamManager::setState(Destination *d, DestState s, const QString &error)
{
	if (s == DestState::Live && d->state != DestState::Live && d->liveSince == 0)
		d->liveSince = QDateTime::currentMSecsSinceEpoch();
	else if (s != DestState::Live && s != DestState::Reconnecting)
		d->liveSince = 0;
	d->state = s;
	d->error = error;
	emit destinationStateChanged(d->id);
}

/* ------------------------------------------------------------------------- */
/* Encoders                                                                  */

bool StreamManager::encodersBusy() const
{
	for (const auto &e : videoEnc)
		if (e && obs_encoder_active(e))
			return true;
	return audioEnc && obs_encoder_active(audioEnc);
}

bool StreamManager::layoutEncoding(Layout l) const
{
	const auto &e = videoEnc[int(l)];
	return e && obs_encoder_active(e);
}

QString StreamManager::activeEncoderName() const
{
	const char *name = encoderId.isEmpty() ? nullptr : obs_encoder_get_display_name(encoderId.toUtf8().constData());
	return name ? QString::fromUtf8(name) : encoderId;
}

void StreamManager::releaseEncoders()
{
	if (encodersBusy())
		return;
	for (auto &e : videoEnc)
		e = nullptr;
	audioEnc = nullptr;
}

void StreamManager::releaseAll()
{
	statsTimer.stop();
	for (auto &o : recOutputs)
		obs_output_force_stop(o);
	recOutputs.clear();
	recSignals.clear();
	for (auto &o : testOutputs)
		obs_output_force_stop(o);
	testOutputs.clear();
	testing = false;
	for (const auto &d : dests) {
		d->signals_.clear();
		if (d->output && obs_output_active(d->output))
			obs_output_force_stop(d->output);
		d->output = nullptr;
		d->service = nullptr;
	}
	live = false;
	recording = false;
	for (auto &e : videoEnc)
		e = nullptr;
	audioEnc = nullptr;
}

bool StreamManager::ensureEncoders(QString *error)
{
	if (encodersBusy())
		return true; // already running for another output: reuse as-is

	Engine &e = Engine::get();
	encoderId = e.pickVideoEncoder();
	const int bitrates[kLayoutCount] = {AppSettings::hBitrate(), AppSettings::vBitrate()};

	for (int i = 0; i < kLayoutCount; ++i) {
		const char *name = i == 0 ? "Video 16:9" : "Video 9:16";
		OBSDataAutoRelease s = videoEncoderSettings(encoderId, bitrates[i]);
		videoEnc[i] = obs_video_encoder_create(encoderId.toUtf8().constData(), name, s, nullptr);
		if (!videoEnc[i] && encoderId != QStringLiteral("obs_x264")) {
			blog(LOG_WARNING, "[MultiBroadcast] Encoder %s failed, falling back to x264",
			     encoderId.toUtf8().constData());
			encoderId = QStringLiteral("obs_x264");
			OBSDataAutoRelease s2 = videoEncoderSettings(encoderId, bitrates[i]);
			videoEnc[i] = obs_video_encoder_create("obs_x264", name, s2, nullptr);
		}
		if (!videoEnc[i]) {
			if (error)
				*error = T("mb.err.encode");
			return false;
		}
		obs_encoder_set_video(videoEnc[i], obs_canvas_get_video(e.canvas(Layout(i))));
	}

	OBSDataAutoRelease as = obs_data_create();
	obs_data_set_int(as, "bitrate", AppSettings::audioBitrate());
	audioEnc = obs_audio_encoder_create("ffmpeg_aac", "Audio AAC", as, 0, nullptr);
	if (!audioEnc) {
		if (error)
			*error = T("mb.err.encode");
		return false;
	}
	obs_encoder_set_audio(audioEnc, obs_get_audio());
	return true;
}

/* ------------------------------------------------------------------------- */
/* Live                                                                      */

static void outputSignal(void *param, calldata_t *cd, const char *what)
{
	auto *d = static_cast<Destination *>(param);
	const QString id = d->id;
	const int code = int(calldata_int(cd, "code"));
	obs_output_t *out = static_cast<obs_output_t *>(calldata_ptr(cd, "output"));
	const char *le = out ? obs_output_get_last_error(out) : nullptr;
	const QString lastError = le ? QString::fromUtf8(le) : QString();
	const QString w = QString::fromLatin1(what);

	QMetaObject::invokeMethod(
		&StreamManager::get(),
		[id, code, lastError, w]() {
			StreamManager &m = StreamManager::get();
			Destination *dest = m.find(id);
			if (!dest)
				return;
			if (w == QStringLiteral("start")) {
				dest->state = DestState::Live;
				dest->error.clear();
				emit m.destinationStateChanged(id);
			} else if (w == QStringLiteral("reconnect")) {
				dest->state = DestState::Reconnecting;
				emit m.destinationStateChanged(id);
			} else if (w == QStringLiteral("reconnect_success")) {
				dest->state = DestState::Live;
				emit m.destinationStateChanged(id);
			} else if (w == QStringLiteral("stop")) {
				m.onOutputStopped(id, code, lastError);
			}
		},
		Qt::QueuedConnection);
}

bool StreamManager::startOutput(Destination *d, QString *error)
{
	const QString k = key(d->id);
	if (k.isEmpty() || d->server.trimmed().isEmpty()) {
		if (error)
			*error = T("mb.dest.missingkey").arg(d->name);
		return false;
	}

	OBSDataAutoRelease ss = obs_data_create();
	obs_data_set_string(ss, "server", d->server.trimmed().toUtf8().constData());
	obs_data_set_string(ss, "key", k.toUtf8().constData());
	d->service = obs_service_create("rtmp_custom", d->name.toUtf8().constData(), ss, nullptr);

	OBSDataAutoRelease os = obs_data_create();
	d->output = obs_output_create("rtmp_output", d->name.toUtf8().constData(), os, nullptr);
	if (!d->service || !d->output) {
		if (error)
			*error = T("mb.err.generic");
		return false;
	}

	obs_output_set_video_encoder(d->output, videoEnc[int(d->layout)]);
	obs_output_set_audio_encoder(d->output, audioEnc, 0);
	obs_output_set_service(d->output, d->service);
	// Built-in automatic reconnection: up to 30 tries, starting after 2 s.
	obs_output_set_reconnect_settings(d->output, 30, 2);

	d->signals_.clear();
	signal_handler_t *sh = obs_output_get_signal_handler(d->output);
	auto connectSig = [&](const char *name, signal_callback_t cb) {
		d->signals_.push_back(std::make_unique<OBSSignal>(sh, name, cb, d));
	};
	connectSig("start", [](void *p, calldata_t *cd) { outputSignal(p, cd, "start"); });
	connectSig("stop", [](void *p, calldata_t *cd) { outputSignal(p, cd, "stop"); });
	connectSig("reconnect", [](void *p, calldata_t *cd) { outputSignal(p, cd, "reconnect"); });
	connectSig("reconnect_success", [](void *p, calldata_t *cd) { outputSignal(p, cd, "reconnect_success"); });

	d->lastBytes = 0;
	d->kbps = 0;
	d->dropped = 0;
	setState(d, DestState::Connecting);
	if (!obs_output_start(d->output)) {
		const char *le = obs_output_get_last_error(d->output);
		if (error)
			*error = errorText(OBS_OUTPUT_ERROR, le ? QString::fromUtf8(le) : QString());
		d->signals_.clear();
		d->output = nullptr;
		d->service = nullptr;
		return false;
	}
	blog(LOG_INFO, "[MultiBroadcast] Starting output '%s' (%s)", d->name.toUtf8().constData(),
	     d->layout == Layout::Vertical ? "9:16" : "16:9");
	return true;
}

void StreamManager::stopOutput(Destination *d)
{
	if (d->output && obs_output_active(d->output)) {
		obs_output_stop(d->output);
		return; // the "stop" signal finishes the clean-up
	}
	d->signals_.clear();
	d->output = nullptr;
	d->service = nullptr;
}

void StreamManager::onOutputStopped(const QString &id, int code, const QString &lastError)
{
	Destination *d = find(id);
	if (!d)
		return;
	d->signals_.clear();
	d->output = nullptr;
	d->service = nullptr;
	d->kbps = 0;

	if (code != OBS_OUTPUT_SUCCESS && !userStopping) {
		setState(d, DestState::Error, errorText(code, lastError));
	} else {
		d->state = DestState::Off;
		refreshIdleStates();
		emit destinationStateChanged(id);
	}
	checkAllStopped();
}

void StreamManager::checkAllStopped()
{
	if (!live)
		return;
	for (const auto &d : dests)
		if (d->output)
			return;
	// Keep "live" while the user still wants it (one platform failed,
	// others may be re-enabled), unless the user pressed End Live.
	if (userStopping) {
		live = false;
		userStopping = false;
		stopStatsIfIdle();
		emit liveChanged(false);
	}
}

bool StreamManager::startLive(QString *error)
{
	if (live)
		return true;
	if (testing) {
		if (error)
			*error = T("mb.test.busy");
		return false;
	}

	std::vector<Destination *> targets;
	for (const auto &d : dests) {
		if (!d->enabled)
			continue;
		if (key(d->id).isEmpty() || d->server.trimmed().isEmpty()) {
			if (error)
				*error = T("mb.dest.missingkey").arg(d->name);
			return false;
		}
		targets.push_back(d.get());
	}
	if (targets.empty()) {
		if (error)
			*error = T("mb.dest.none");
		return false;
	}

	if (!ensureEncoders(error))
		return false;

	userStopping = false;
	int started = 0;
	QStringList errors;
	for (Destination *d : targets) {
		QString err;
		if (startOutput(d, &err))
			started++;
		else {
			setState(d, DestState::Error, err);
			errors << d->name + QStringLiteral(": ") + err;
		}
	}
	if (started == 0) {
		if (error)
			*error = errors.join(QStringLiteral("\n\n"));
		return false;
	}

	live = true;
	liveStart = QDateTime::currentSecsSinceEpoch();
	statsTimer.start();
	emit liveChanged(true);
	if (!errors.isEmpty() && error)
		*error = errors.join(QStringLiteral("\n\n"));
	return true;
}

void StreamManager::stopLive()
{
	if (!live)
		return;
	userStopping = true;
	bool any = false;
	for (const auto &d : dests) {
		if (d->output && obs_output_active(d->output)) {
			obs_output_stop(d->output);
			any = true;
		} else if (d->output) {
			stopOutput(d.get());
		}
	}
	if (!any)
		checkAllStopped();
}

void StreamManager::reconnect(const QString &id)
{
	Destination *d = find(id);
	if (!d || !live)
		return;
	if (d->output && obs_output_active(d->output))
		return;
	d->enabled = true;
	save();
	QString err;
	if (!ensureEncoders(&err) || !startOutput(d, &err))
		setState(d, DestState::Error, err);
}

qint64 StreamManager::liveSeconds() const
{
	return live ? QDateTime::currentSecsSinceEpoch() - liveStart : 0;
}

/* ------------------------------------------------------------------------- */
/* Recording                                                                 */

bool StreamManager::startRecording(QString *error)
{
	if (recording)
		return true;
	if (!ensureEncoders(error))
		return false;

	recFolder = AppSettings::recFolder();
	QDir().mkpath(recFolder);
	const QString fmt = AppSettings::recFormat();
	const QString which = AppSettings::recLayouts();
	const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH-mm-ss"));

	recOutputs.clear();
	recSignals.clear();
	for (int i = 0; i < kLayoutCount; ++i) {
		if (which == QStringLiteral("h") && i != 0)
			continue;
		if (which == QStringLiteral("v") && i != 1)
			continue;
		const QString file = QDir(recFolder).filePath(
			QStringLiteral("MultiBroadcast %1 %2.%3").arg(stamp, i == 0 ? "16x9" : "9x16", fmt));
		OBSDataAutoRelease s = obs_data_create();
		obs_data_set_string(s, "path", file.toUtf8().constData());
		const char *outId = fmt == QStringLiteral("mp4") ? "mp4_output" : "ffmpeg_muxer";
		OBSOutputAutoRelease out = obs_output_create(outId, i == 0 ? "Record 16:9" : "Record 9:16", s, nullptr);
		if (!out)
			continue;
		obs_output_set_video_encoder(out, videoEnc[i]);
		obs_output_set_audio_encoder(out, audioEnc, 0);
		if (!obs_output_start(out)) {
			const char *le = obs_output_get_last_error(out);
			if (error)
				*error = le ? QString::fromUtf8(le) : T("mb.err.generic");
			for (auto &o : recOutputs)
				obs_output_stop(o);
			recOutputs.clear();
			return false;
		}
		recOutputs.push_back(std::move(out));
	}
	if (recOutputs.empty()) {
		if (error)
			*error = T("mb.err.generic");
		return false;
	}
	recording = true;
	recStart = QDateTime::currentSecsSinceEpoch();
	statsTimer.start();
	emit recordingChanged(true);
	return true;
}

void StreamManager::stopRecording()
{
	if (!recording)
		return;
	for (auto &o : recOutputs)
		obs_output_stop(o);
	recOutputs.clear();
	recSignals.clear();
	recording = false;
	stopStatsIfIdle();
	emit recordingChanged(false);
}

qint64 StreamManager::recordSeconds() const
{
	return recording ? QDateTime::currentSecsSinceEpoch() - recStart : 0;
}

QString StreamManager::lastRecordingFolder() const
{
	return recFolder.isEmpty() ? AppSettings::recFolder() : recFolder;
}

/* ------------------------------------------------------------------------- */
/* Test mode                                                                 */

bool StreamManager::startTest(QString *error)
{
	if (testing)
		return true;
	if (live) {
		if (error)
			*error = T("mb.test.whilelive");
		return false;
	}
	if (!ensureEncoders(error))
		return false;

	// Encode the layouts the enabled platforms use (both if none is on yet).
	bool used[kLayoutCount] = {false, false};
	for (const auto &d : dests)
		if (d->enabled)
			used[int(d->layout)] = true;
	if (!used[0] && !used[1])
		used[0] = used[1] = true;

	testOutputs.clear();
	for (int i = 0; i < kLayoutCount; ++i) {
		if (!used[i])
			continue;
		OBSOutputAutoRelease out =
			obs_output_create("null_output", i == 0 ? "Test 16:9" : "Test 9:16", nullptr, nullptr);
		if (!out)
			continue;
		obs_output_set_video_encoder(out, videoEnc[i]);
		obs_output_set_audio_encoder(out, audioEnc, 0);
		if (!obs_output_start(out)) {
			const char *le = obs_output_get_last_error(out);
			if (error)
				*error = le ? QString::fromUtf8(le) : T("mb.err.encode");
			for (auto &o : testOutputs)
				obs_output_stop(o);
			testOutputs.clear();
			return false;
		}
		testOutputs.push_back(std::move(out));
	}
	if (testOutputs.empty()) {
		if (error)
			*error = T("mb.err.generic");
		return false;
	}
	blog(LOG_INFO, "[MultiBroadcast] Test mode started (%d layout(s), encoder %s)", int(testOutputs.size()),
	     encoderId.toUtf8().constData());
	testing = true;
	testStart = QDateTime::currentSecsSinceEpoch();
	statsTimer.start();
	emit testChanged(true);
	return true;
}

void StreamManager::stopTest()
{
	if (!testing)
		return;
	for (auto &o : testOutputs)
		obs_output_stop(o);
	testOutputs.clear();
	testing = false;
	blog(LOG_INFO, "[MultiBroadcast] Test mode stopped");
	stopStatsIfIdle();
	emit testChanged(false);
}

qint64 StreamManager::testSeconds() const
{
	return testing ? QDateTime::currentSecsSinceEpoch() - testStart : 0;
}

void StreamManager::stopStatsIfIdle()
{
	if (!live && !recording && !testing)
		statsTimer.stop();
}

/* ------------------------------------------------------------------------- */
/* Stats                                                                     */

void StreamManager::updateStats()
{
	for (const auto &d : dests) {
		if (!d->output || !obs_output_active(d->output)) {
			d->kbps = 0;
			continue;
		}
		const uint64_t bytes = obs_output_get_total_bytes(d->output);
		if (d->lastBytes && bytes >= d->lastBytes)
			d->kbps = int((bytes - d->lastBytes) * 8 / 1000);
		d->lastBytes = bytes;
		d->dropped = obs_output_get_frames_dropped(d->output);
	}
	emit statsUpdated();
}

double StreamManager::neededUploadMbps() const
{
	double kbps = 0;
	for (const auto &d : dests) {
		if (!d->enabled)
			continue;
		kbps += (d->layout == Layout::Vertical ? AppSettings::vBitrate() : AppSettings::hBitrate());
		kbps += AppSettings::audioBitrate();
	}
	// 30 % margin: connections are never perfectly steady.
	return kbps * 1.3 / 1000.0;
}

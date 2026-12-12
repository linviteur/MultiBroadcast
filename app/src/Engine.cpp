// SPDX-License-Identifier: GPL-2.0-or-later
#include "Engine.hpp"
#include "AppSettings.hpp"
#include "Lang.hpp"

#include <QDir>
#include <QFileInfo>

#include <util/platform.h>

#include <cstring>

#ifndef DL_D3D11
#define DL_D3D11 "libobs-d3d11.dll"
#endif
#ifndef DL_OPENGL
#define DL_OPENGL "libobs-opengl.so"
#endif

namespace {
constexpr uint32_t kTransitionChannel = 0;
constexpr uint32_t kDesktopChannel = 1;
constexpr uint32_t kMicChannel = 3;
const char *kNoiseFilterName = "MB Noise Reduction";

// Encoders we prefer, best first. Hardware (GPU) encoders come before x264.
const char *kPreferredEncoders[] = {
	"obs_nvenc_h264_tex",  // NVIDIA
	"h264_texture_amf",    // AMD
	"obs_qsv11_v2",        // Intel Quick Sync
	"obs_nvenc_h264_soft", // NVIDIA (CPU frames)
	"h264_fallback_amf",   // AMD (CPU frames)
	"obs_qsv11_soft_v2",   // Intel (CPU frames)
	"obs_x264",            // Software (processor)
};

void fillVideoInfo(obs_video_info &ovi, QSize size)
{
	ovi = {};
#ifdef _WIN32
	ovi.graphics_module = DL_D3D11;
#else
	ovi.graphics_module = DL_OPENGL;
#endif
	ovi.fps_num = uint32_t(AppSettings::fps());
	ovi.fps_den = 1;
	ovi.base_width = uint32_t(size.width());
	ovi.base_height = uint32_t(size.height());
	ovi.output_width = ovi.base_width;
	ovi.output_height = ovi.base_height;
	ovi.output_format = VIDEO_FORMAT_NV12;
	ovi.adapter = 0;
	ovi.gpu_conversion = true;
	ovi.colorspace = VIDEO_CS_709;
	ovi.range = VIDEO_RANGE_PARTIAL;
	ovi.scale_type = OBS_SCALE_BICUBIC;
}

QString videoErrorText(int code)
{
	switch (code) {
	case OBS_VIDEO_MODULE_NOT_FOUND:
	case OBS_VIDEO_NOT_SUPPORTED:
	case OBS_VIDEO_INVALID_PARAM:
		return T("mb.err.video");
	case OBS_VIDEO_CURRENTLY_ACTIVE:
		return T("mb.set.applylive");
	default:
		return T("mb.err.generic");
	}
}
} // namespace

Engine &Engine::get()
{
	static Engine engine;
	return engine;
}

bool Engine::startup(QString *error)
{
	if (started)
		return true;

	const QString pluginConfig = QDir(AppSettings::dataDir()).filePath(QStringLiteral("plugin_config"));
	QDir().mkpath(pluginConfig);

	if (!obs_startup(Lang::obsLocale(), pluginConfig.toUtf8().constData(), nullptr)) {
		if (error)
			*error = QStringLiteral("obs_startup failed");
		return false;
	}
	started = true;

	// Audio first, then video, then modules (same order as OBS Studio).
	obs_audio_info2 ai = {};
	ai.samples_per_sec = 48000;
	ai.speakers = SPEAKERS_STEREO;
	if (!obs_reset_audio2(&ai)) {
		if (error)
			*error = QStringLiteral("audio reset failed");
		return false;
	}

	obs_video_info ovi;
	fillVideoInfo(ovi, AppSettings::hResolution());
	int ret = obs_reset_video(&ovi);
	if (ret != OBS_VIDEO_SUCCESS) {
		if (error)
			*error = videoErrorText(ret);
		return false;
	}

	if (!obs_load_core_modules())
		blog(LOG_WARNING, "[MultiBroadcast] Some core modules failed to load");
	loadExtraPlugins();
	obs_post_load_modules();
	obs_log_loaded_modules();

	mainCanvas = obs_get_main_canvas();

	// Second canvas for the vertical 9:16 layout. It does not mix audio: all
	// audio comes from the main mix, so nothing is heard twice.
	obs_video_info vovi;
	fillVideoInfo(vovi, AppSettings::vResolution());
	verticalCanvas = obs_canvas_create_private("MultiBroadcast Vertical", &vovi, ACTIVATE | SCENE_REF);
	if (!verticalCanvas) {
		if (error)
			*error = QStringLiteral("could not create the vertical canvas");
		return false;
	}

	createTransitions();
	return true;
}

void Engine::shutdown()
{
	if (!started)
		return;

	obs_set_output_source(kTransitionChannel, nullptr);
	obs_set_output_source(kDesktopChannel, nullptr);
	obs_set_output_source(kMicChannel, nullptr);
	if (verticalCanvas) {
		obs_canvas_set_channel(verticalCanvas, kTransitionChannel, nullptr);
		obs_canvas_remove(verticalCanvas);
	}
	for (auto &t : transitions)
		t = nullptr;
	desktop = nullptr;
	mic = nullptr;
	verticalCanvas = nullptr;
	mainCanvas = nullptr;

	obs_shutdown();
	started = false;
	blog(LOG_INFO, "[MultiBroadcast] Number of memory leaks: %ld", bnum_allocs());
}

bool Engine::resetVideo(QString *error)
{
	obs_video_info ovi;
	fillVideoInfo(ovi, AppSettings::hResolution());
	int ret = obs_reset_video(&ovi);
	if (ret != OBS_VIDEO_SUCCESS) {
		if (error)
			*error = videoErrorText(ret);
		return false;
	}

	obs_video_info vovi;
	fillVideoInfo(vovi, AppSettings::vResolution());
	if (!obs_canvas_reset_video(verticalCanvas, &vovi)) {
		if (error)
			*error = T("mb.err.generic");
		return false;
	}
	emit videoReset();
	return true;
}

obs_canvas_t *Engine::canvas(Layout l) const
{
	return l == Layout::Horizontal ? mainCanvas.Get() : verticalCanvas.Get();
}

QSize Engine::canvasSize(Layout l) const
{
	obs_video_info ovi = {};
	if (canvas(l) && obs_canvas_get_video_info(canvas(l), &ovi))
		return QSize(int(ovi.base_width), int(ovi.base_height));
	return l == Layout::Horizontal ? AppSettings::hResolution() : AppSettings::vResolution();
}

/* ------------------------------------------------------------------------- */
/* Audio                                                                     */

void Engine::createAudioSources(obs_data_t *data)
{
	OBSDataAutoRelease desktopData = data ? obs_data_get_obj(data, "desktop") : nullptr;
	OBSDataAutoRelease micData = data ? obs_data_get_obj(data, "mic") : nullptr;

#ifdef _WIN32
	const char *outputId = "wasapi_output_capture";
	const char *inputId = "wasapi_input_capture";
#else
	const char *outputId = "pulse_output_capture";
	const char *inputId = "pulse_input_capture";
#endif

	if (desktopData) {
		desktop = obs_load_private_source(desktopData);
	}
	if (!desktop) {
		OBSDataAutoRelease s = obs_data_create();
		obs_data_set_string(s, "device_id", "default");
		desktop = obs_source_create_private(outputId, "Desktop Audio", s);
	}

	if (micData) {
		mic = obs_load_private_source(micData);
	}
	if (!mic) {
		OBSDataAutoRelease s = obs_data_create();
		obs_data_set_string(s, "device_id", "default");
		mic = obs_source_create_private(inputId, "Microphone", s);
		// Noise reduction is on by default for the microphone.
		setNoiseSuppression(true);
	}

	obs_set_output_source(kDesktopChannel, desktop);
	obs_set_output_source(kMicChannel, mic);
}

void Engine::loadAudio(obs_data_t *data)
{
	createAudioSources(data);
}

obs_data_t *Engine::saveAudio() const
{
	obs_data_t *data = obs_data_create();
	if (desktop) {
		OBSDataAutoRelease d = obs_save_source(desktop);
		obs_data_set_obj(data, "desktop", d);
	}
	if (mic) {
		OBSDataAutoRelease m = obs_save_source(mic);
		obs_data_set_obj(data, "mic", m);
	}
	return data;
}

bool Engine::noiseSuppression() const
{
	if (!mic)
		return false;
	OBSSourceAutoRelease f = obs_source_get_filter_by_name(mic, kNoiseFilterName);
	return f && obs_source_enabled(f);
}

void Engine::setNoiseSuppression(bool on)
{
	if (!mic)
		return;
	OBSSourceAutoRelease f = obs_source_get_filter_by_name(mic, kNoiseFilterName);
	if (!f && on) {
		OBSDataAutoRelease s = obs_data_create();
		obs_data_set_string(s, "method", "rnnoise");
		f = obs_source_create_private("noise_suppress_filter", kNoiseFilterName, s);
		if (f)
			obs_source_filter_add(mic, f);
	}
	if (f)
		obs_source_set_enabled(f, on);
}

/* ------------------------------------------------------------------------- */
/* Extra plugins shipped with MultiBroadcast                                 */

void Engine::loadExtraPlugins()
{
	// Only the plugins we ship, from our own folder: never plugins of an OBS
	// Studio installed on the same PC.
	static const char *const kPlugins[] = {"obs-backgroundremoval"};
	for (const char *name : kPlugins) {
#ifdef _WIN32
		const QString bin = QStringLiteral("../../obs-plugins/64bit/%1.dll").arg(QString::fromLatin1(name));
#else
		const QString bin = QStringLiteral("../../obs-plugins/64bit/%1.so").arg(QString::fromLatin1(name));
#endif
		const QString data = QStringLiteral("../../data/obs-plugins/%1").arg(QString::fromLatin1(name));
		if (!QFileInfo::exists(bin)) {
			blog(LOG_INFO, "[MultiBroadcast] Plugin %s not installed", name);
			continue;
		}
		obs_module_t *module = nullptr;
		const int ret = obs_open_module(&module, bin.toUtf8().constData(), data.toUtf8().constData());
		if (ret != MODULE_SUCCESS || !module) {
			blog(LOG_WARNING, "[MultiBroadcast] Could not open plugin %s (code %d)", name, ret);
			continue;
		}
		if (!obs_init_module(module))
			blog(LOG_WARNING, "[MultiBroadcast] Plugin %s failed to start", name);
		else
			blog(LOG_INFO, "[MultiBroadcast] Plugin %s loaded", name);
	}
}

bool Engine::hasSourceType(const char *id)
{
	const char *type = nullptr;
	for (size_t i = 0; obs_enum_filter_types(i, &type); ++i)
		if (strcmp(type, id) == 0)
			return true;
	for (size_t i = 0; obs_enum_input_types(i, &type); ++i)
		if (strcmp(type, id) == 0)
			return true;
	return false;
}

/* ------------------------------------------------------------------------- */
/* Transitions                                                               */

void Engine::createTransitions()
{
	transitionId = AppSettings::ini().value("scenes/transition", "fade_transition").toString();
	transitionMs = AppSettings::ini().value("scenes/transition_ms", 400).toInt();
	setTransitionType(transitionId);
}

void Engine::setTransitionType(const QString &id)
{
	OBSSourceAutoRelease oldActive[kLayoutCount];
	for (int i = 0; i < kLayoutCount; ++i)
		if (transitions[i])
			oldActive[i] = obs_transition_get_active_source(transitions[i]);

	transitionId = id;
	AppSettings::ini().setValue("scenes/transition", id);

	for (int i = 0; i < kLayoutCount; ++i) {
		const char *name = i == 0 ? "Transition 16:9" : "Transition 9:16";
		OBSSourceAutoRelease tr = obs_source_create_private(id.toUtf8().constData(), name, nullptr);
		if (!tr)
			tr = obs_source_create_private("fade_transition", name, nullptr);
		if (oldActive[i])
			obs_transition_set(tr, oldActive[i]);

		if (i == 0)
			obs_set_output_source(kTransitionChannel, tr);
		else
			obs_canvas_set_channel(verticalCanvas, kTransitionChannel, tr);
		transitions[i] = std::move(tr);
	}
}

/* ------------------------------------------------------------------------- */
/* Encoders                                                                  */

bool Engine::isHardwareEncoder(const QString &id)
{
	return id != QStringLiteral("obs_x264");
}

QList<QPair<QString, QString>> Engine::availableVideoEncoders() const
{
	QList<QPair<QString, QString>> list;
	for (const char *pref : kPreferredEncoders) {
		const char *id = nullptr;
		for (size_t i = 0; obs_enum_encoder_types(i, &id); ++i) {
			if (strcmp(id, pref) != 0)
				continue;
			uint32_t caps = obs_get_encoder_caps(id);
			if (caps & (OBS_ENCODER_CAP_DEPRECATED | OBS_ENCODER_CAP_INTERNAL))
				continue;
			const char *name = obs_encoder_get_display_name(id);
			list.append({QString::fromUtf8(id), QString::fromUtf8(name ? name : id)});
		}
	}
	return list;
}

QString Engine::pickVideoEncoder() const
{
	const auto list = availableVideoEncoders();
	const QString wanted = AppSettings::encoder();
	if (wanted != QStringLiteral("auto")) {
		for (const auto &e : list)
			if (e.first == wanted)
				return wanted;
	}
	return list.isEmpty() ? QStringLiteral("obs_x264") : list.first().first;
}

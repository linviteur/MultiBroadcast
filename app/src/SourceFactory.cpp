// SPDX-License-Identifier: GPL-2.0-or-later
#include "SourceFactory.hpp"
#include "Engine.hpp"
#include "Timers.hpp"
#include "Lang.hpp"

namespace {
#ifdef _WIN32
const char *kTextId = "text_gdiplus";
#else
const char *kTextId = "text_ft2_source";
#endif

obs_data_t *fontData(int size)
{
	obs_data_t *font = obs_data_create();
#ifdef _WIN32
	obs_data_set_string(font, "face", "Segoe UI");
#else
	obs_data_set_string(font, "face", "Sans Serif");
#endif
	obs_data_set_string(font, "style", "Bold");
	obs_data_set_int(font, "size", size);
	obs_data_set_int(font, "flags", 1); // bold
	return font;
}
} // namespace

namespace SourceFactory {

QString defaultName(SourceKind kind)
{
	switch (kind) {
	case SourceKind::Screen:
		return T("mb.source.screen");
	case SourceKind::Window:
		return T("mb.source.window");
	case SourceKind::Camera:
		return T("mb.source.camera");
	case SourceKind::Image:
		return T("mb.source.image");
	case SourceKind::Background:
		return T("mb.source.background");
	case SourceKind::Text:
		return T("mb.source.text");
	case SourceKind::Banner:
		return T("mb.source.banner");
	case SourceKind::Color:
		return T("mb.source.color");
	case SourceKind::Media:
		return T("mb.source.media");
	case SourceKind::Timer:
		return T("mb.source.timer");
	case SourceKind::Chat:
		return T("mb.source.chat");
	case SourceKind::Pinned:
		return T("mb.source.pinned");
	case SourceKind::Alerts:
		return T("mb.source.alerts");
	}
	return QStringLiteral("Source");
}

Placement placementFor(SourceKind kind)
{
	switch (kind) {
	case SourceKind::Screen:
	case SourceKind::Window:
	case SourceKind::Image:
	case SourceKind::Media:
		return Placement::Fit;
	case SourceKind::Background:
	case SourceKind::Color:
		return Placement::Cover;
	case SourceKind::Camera:
		return Placement::Camera;
	case SourceKind::Text:
	case SourceKind::Timer:
	case SourceKind::Alerts:
		return Placement::Title;
	case SourceKind::Chat:
		return Placement::ChatBox;
	case SourceKind::Pinned:
		return Placement::Pinned;
	case SourceKind::Banner:
		return Placement::Banner;
	}
	return Placement::Center;
}

bool needsSetup(SourceKind kind)
{
	switch (kind) {
	case SourceKind::Window:
	case SourceKind::Image:
	case SourceKind::Background:
	case SourceKind::Media:
	case SourceKind::Camera:
		return true;
	default:
		return false;
	}
}

obs_source_t *createScreen(const QString &name)
{
	OBSDataAutoRelease s = obs_data_create();
	obs_data_set_bool(s, "capture_cursor", true);
#ifdef _WIN32
	return SceneModel::get().createSource("monitor_capture", name, s);
#else
	return SceneModel::get().createSource("xshm_input", name, s);
#endif
}

obs_source_t *createColor(const QString &name, uint32_t abgr)
{
	OBSDataAutoRelease s = obs_data_create();
	obs_data_set_int(s, "color", abgr);
	obs_data_set_int(s, "width", 1920);
	obs_data_set_int(s, "height", 1920);
	return SceneModel::get().createSource("color_source", name, s);
}

obs_source_t *createText(const QString &name, const QString &text, int size)
{
	OBSDataAutoRelease s = obs_data_create();
	OBSDataAutoRelease font = fontData(size);
	obs_data_set_obj(s, "font", font);
	obs_data_set_string(s, "text", text.toUtf8().constData());
#ifdef _WIN32
	obs_data_set_int(s, "color", 0xFFFFFF);
	obs_data_set_bool(s, "outline", true);
	obs_data_set_int(s, "outline_size", 6);
	obs_data_set_int(s, "outline_color", 0x000000);
	obs_data_set_string(s, "align", "center");
#else
	obs_data_set_bool(s, "outline", true);
#endif
	return SceneModel::get().createSource(kTextId, name, s);
}

obs_source_t *createBanner(const QString &name, const QString &text)
{
	OBSDataAutoRelease s = obs_data_create();
	OBSDataAutoRelease font = fontData(56);
	obs_data_set_obj(s, "font", font);
	// Some spaces after the text so the loop doesn't look glued together.
	obs_data_set_string(s, "text", (text + QStringLiteral("        ")).toUtf8().constData());
#ifdef _WIN32
	obs_data_set_int(s, "color", 0xFFFFFF);
	obs_data_set_int(s, "bk_color", 0x5C3BFF); // BGR: pink/red
	obs_data_set_int(s, "bk_opacity", 85);
#endif
	obs_source_t *src = SceneModel::get().createSource(kTextId, name, s);
	if (!src)
		return nullptr;

	OBSDataAutoRelease fs = obs_data_create();
	obs_data_set_double(fs, "speed_x", 120.0);
	obs_data_set_double(fs, "speed_y", 0.0);
	obs_data_set_bool(fs, "limit_cx", true);
	obs_data_set_int(fs, "cx", 1920);
	obs_data_set_bool(fs, "loop", true);
	OBSSourceAutoRelease scroll = obs_source_create_private("scroll_filter", "Scroll", fs);
	if (scroll)
		obs_source_filter_add(src, scroll);
	return src;
}

obs_source_t *createTimer(const QString &name)
{
	obs_source_t *src = createText(name, QStringLiteral("05:00"), 120);
	if (src)
		TimerService::makeTimer(src);
	return src;
}

namespace {
// A text box with a fixed size, so it does not jump around as lines come and go.
obs_source_t *createBox(const QString &name, const QString &sample, int size, int width, int height,
			bool background, const char *valign, const char *role)
{
	OBSDataAutoRelease s = obs_data_create();
	OBSDataAutoRelease font = fontData(size);
	obs_data_set_obj(s, "font", font);
	obs_data_set_string(s, "text", sample.toUtf8().constData());
#ifdef _WIN32
	obs_data_set_int(s, "color", 0xFFFFFF);
	obs_data_set_bool(s, "outline", true);
	obs_data_set_int(s, "outline_size", 3);
	obs_data_set_int(s, "outline_color", 0x000000);
	obs_data_set_bool(s, "extents", true);
	obs_data_set_int(s, "extents_cx", width);
	obs_data_set_int(s, "extents_cy", height);
	obs_data_set_bool(s, "extents_wrap", true);
	obs_data_set_string(s, "align", "left");
	obs_data_set_string(s, "valign", valign);
	if (background) {
		obs_data_set_int(s, "bk_color", 0x2A1A12); // BGR: dark blue
		obs_data_set_int(s, "bk_opacity", 70);
	}
#else
	(void)width;
	(void)height;
	(void)background;
	(void)valign;
	obs_data_set_bool(s, "outline", true);
#endif
	obs_data_set_string(s, "mb_overlay", role);
	return SceneModel::get().createSource(kTextId, name, s);
}
} // namespace

obs_source_t *createChatBox(const QString &name)
{
	return createBox(name, QStringLiteral(" "), 34, 700, 420, false, "bottom", "chat");
}

obs_source_t *createPinned(const QString &name)
{
	return createBox(name, QStringLiteral(" "), 40, 900, 130, true, "center", "pinned");
}

obs_source_t *createAlerts(const QString &name)
{
	OBSDataAutoRelease s = obs_data_create();
	OBSDataAutoRelease font = fontData(64);
	obs_data_set_obj(s, "font", font);
	obs_data_set_string(s, "text", " ");
#ifdef _WIN32
	obs_data_set_int(s, "color", 0x55DDFF); // BGR: warm yellow
	obs_data_set_bool(s, "outline", true);
	obs_data_set_int(s, "outline_size", 6);
	obs_data_set_int(s, "outline_color", 0x000000);
	obs_data_set_string(s, "align", "center");
#endif
	obs_data_set_string(s, "mb_overlay", "alerts");
	return SceneModel::get().createSource(kTextId, name, s);
}

namespace {
const char *kBgFilterName = "MB Background";
const char *kBgFilterId = "background_removal";
} // namespace

bool backgroundEffectsAvailable()
{
	return Engine::hasSourceType(kBgFilterId);
}

BackgroundEffect backgroundEffect(obs_source_t *camera)
{
	OBSSourceAutoRelease f = obs_source_get_filter_by_name(camera, kBgFilterName);
	if (!f || !obs_source_enabled(f))
		return BackgroundEffect::None;
	OBSDataAutoRelease s = obs_source_get_settings(f);
	return obs_data_get_int(s, "blur_background") > 0 ? BackgroundEffect::Blur : BackgroundEffect::Remove;
}

void setBackgroundEffect(obs_source_t *camera, BackgroundEffect effect)
{
	OBSSourceAutoRelease f = obs_source_get_filter_by_name(camera, kBgFilterName);
	if (effect == BackgroundEffect::None) {
		if (f)
			obs_source_set_enabled(f, false);
		return;
	}
	OBSDataAutoRelease s = obs_data_create();
	// Blur keeps the room, softly blurred; 0 makes the background transparent so
	// what is behind the camera in the scene shows through.
	obs_data_set_int(s, "blur_background", effect == BackgroundEffect::Blur ? 10 : 0);
	obs_data_set_bool(s, "enable_threshold", true);
	obs_data_set_double(s, "threshold", 0.5);
	obs_data_set_double(s, "smooth_contour", 0.5);
	obs_data_set_double(s, "feather", 0.05);
	if (!f) {
		f = obs_source_create_private(kBgFilterId, kBgFilterName, s);
		if (!f)
			return;
		obs_source_filter_add(camera, f);
	} else {
		obs_source_update(f, s);
	}
	obs_source_set_enabled(f, true);
}

obs_source_t *create(SourceKind kind, const QString &name)
{
	OBSDataAutoRelease s = obs_data_create();
	switch (kind) {
	case SourceKind::Screen:
		return createScreen(name);
	case SourceKind::Window:
#ifdef _WIN32
		obs_data_set_bool(s, "cursor", true);
		return SceneModel::get().createSource("window_capture", name, s);
#else
		return SceneModel::get().createSource("xcomposite_input", name, s);
#endif
	case SourceKind::Camera:
#ifdef _WIN32
		return SceneModel::get().createSource("dshow_input", name, s);
#else
		return SceneModel::get().createSource("v4l2_input", name, s);
#endif
	case SourceKind::Image:
	case SourceKind::Background:
		return SceneModel::get().createSource("image_source", name, s);
	case SourceKind::Text:
		return createText(name, T("mb.source.default.text"), 96);
	case SourceKind::Banner:
		return createBanner(name, T("mb.source.default.banner"));
	case SourceKind::Color:
		return createColor(name, 0xFF2B1A12);
	case SourceKind::Media:
		obs_data_set_bool(s, "looping", true);
		return SceneModel::get().createSource("ffmpeg_source", name, s);
	case SourceKind::Timer:
		return createTimer(name);
	case SourceKind::Chat:
		return createChatBox(name);
	case SourceKind::Pinned:
		return createPinned(name);
	case SourceKind::Alerts:
		return createAlerts(name);
	}
	return nullptr;
}

} // namespace SourceFactory

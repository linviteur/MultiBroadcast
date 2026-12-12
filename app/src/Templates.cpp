// SPDX-License-Identifier: GPL-2.0-or-later
#include "Templates.hpp"
#include "Lang.hpp"
#include "SceneModel.hpp"
#include "SourceFactory.hpp"

#include <cstring>
#include <functional>

namespace {

// Uses a source of this type that already exists (so your webcam or screen is
// shared by every scene), or creates one.
OBSSource reuse(const char *id, const char *overlay, const std::function<obs_source_t *()> &make)
{
	for (const OBSSource &s : SceneModel::get().allSources()) {
		const char *sid = obs_source_get_unversioned_id(s);
		if (!sid || strcmp(sid, id) != 0)
			continue;
		OBSDataAutoRelease st = obs_source_get_settings(s);
		const char *role = obs_data_get_string(st, "mb_overlay");
		if (overlay ? strcmp(role, overlay) == 0 : (!role || !*role))
			return s;
	}
	OBSSourceAutoRelease created = make();
	return OBSSource(created.Get());
}

#ifdef _WIN32
const char *kCamId = "dshow_input";
const char *kScreenId = "monitor_capture";
const char *kTextId = "text_gdiplus";
#else
const char *kCamId = "v4l2_input";
const char *kScreenId = "xshm_input";
const char *kTextId = "text_ft2_source";
#endif

OBSSource camera()
{
	return reuse(kCamId, nullptr,
		     []() { return SourceFactory::create(SourceKind::Camera, T("mb.source.camera")); });
}
OBSSource screen()
{
	return reuse(kScreenId, nullptr, []() { return SourceFactory::createScreen(T("mb.source.screen")); });
}
OBSSource chat()
{
	return reuse(kTextId, "chat", []() { return SourceFactory::createChatBox(T("mb.source.chat")); });
}
OBSSource pinned()
{
	return reuse(kTextId, "pinned", []() { return SourceFactory::createPinned(T("mb.source.pinned")); });
}
OBSSource alerts()
{
	return reuse(kTextId, "alerts", []() { return SourceFactory::createAlerts(T("mb.source.alerts")); });
}

void put(const OBSSource &s, Placement p)
{
	if (s)
		SceneModel::get().addToCurrent(s, p);
}

int newScene(const char *nameKey)
{
	SceneModel &m = SceneModel::get();
	QString name = T(nameKey);
	for (int n = 2;; ++n) {
		bool used = false;
		for (int i = 0; i < m.count(); ++i)
			used = used || m.name(i) == name;
		if (!used)
			break;
		name = T(nameKey) + QStringLiteral(" %1").arg(n);
	}
	const int idx = m.addScene(name);
	m.setCurrent(idx, false);
	return idx;
}

void titleScene(const char *nameKey, const char *textKey, uint32_t color, bool timer)
{
	newScene(nameKey);
	OBSSourceAutoRelease bg = SourceFactory::createColor(QStringLiteral("Background"), color);
	put(OBSSource(bg.Get()), Placement::Cover);
	OBSSourceAutoRelease text = SourceFactory::createText(T(textKey), T(textKey), 110);
	put(OBSSource(text.Get()), Placement::Center);
	if (timer) {
		OBSSourceAutoRelease t = SourceFactory::createTimer(T("mb.source.timer"));
		put(OBSSource(t.Get()), Placement::Title);
	}
	put(chat(), Placement::ChatBox);
}

} // namespace

namespace Templates {

QStringList ids()
{
	return {QStringLiteral("chatting"), QStringLiteral("gaming"), QStringLiteral("tutorial"), QStringLiteral("pack")};
}

QString label(const QString &id)
{
	return T(("mb.tpl." + id.toUtf8()).constData());
}

int add(const QString &id)
{
	int first = -1;
	if (id == QStringLiteral("chatting")) {
		first = newScene("mb.tpl.scene.chatting");
		put(camera(), Placement::Cover);
		put(chat(), Placement::ChatBox);
		put(pinned(), Placement::Pinned);
		put(alerts(), Placement::Title);
	} else if (id == QStringLiteral("gaming")) {
		first = newScene("mb.tpl.scene.gaming");
		put(screen(), Placement::Fit);
		put(camera(), Placement::Camera);
		put(chat(), Placement::ChatBox);
		put(alerts(), Placement::Title);
	} else if (id == QStringLiteral("tutorial")) {
		first = newScene("mb.tpl.scene.tutorial");
		put(screen(), Placement::Fit);
		put(camera(), Placement::Camera);
		put(pinned(), Placement::Pinned);
	} else if (id == QStringLiteral("pack")) {
		first = SceneModel::get().count();
		titleScene("mb.scene.default.starting", "mb.scene.text.starting", 0xFF4A2A1E, true);
		titleScene("mb.scene.default.break", "mb.scene.text.break", 0xFF3B2A4A, false);
		titleScene("mb.scene.default.ending", "mb.scene.text.ending", 0xFF2A1E4A, false);
	}
	if (first >= 0) {
		SceneModel::get().setCurrent(first);
		SceneModel::get().save();
	}
	return first;
}

} // namespace Templates

// SPDX-License-Identifier: GPL-2.0-or-later
#include "SceneModel.hpp"
#include "AppSettings.hpp"
#include "Lang.hpp"
#include "SourceFactory.hpp"

#include <QFile>
#include <QUuid>

#include <util/platform.h>

#include <cstring>

namespace {

obs_data_t *saveItem(obs_sceneitem_t *item)
{
	obs_data_t *d = obs_data_create();
	obs_source_t *src = obs_sceneitem_get_source(item);
	obs_data_set_string(d, "uuid", obs_source_get_uuid(src));
	obs_data_set_string(d, "name", obs_source_get_name(src));
	obs_data_set_bool(d, "visible", obs_sceneitem_visible(item));
	obs_data_set_bool(d, "locked", obs_sceneitem_locked(item));

	obs_transform_info info;
	obs_sceneitem_get_info2(item, &info);
	obs_data_set_double(d, "pos_x", info.pos.x);
	obs_data_set_double(d, "pos_y", info.pos.y);
	obs_data_set_double(d, "rot", info.rot);
	obs_data_set_double(d, "scale_x", info.scale.x);
	obs_data_set_double(d, "scale_y", info.scale.y);
	obs_data_set_int(d, "align", info.alignment);
	obs_data_set_int(d, "bounds_type", info.bounds_type);
	obs_data_set_int(d, "bounds_align", info.bounds_alignment);
	obs_data_set_double(d, "bounds_x", info.bounds.x);
	obs_data_set_double(d, "bounds_y", info.bounds.y);
	obs_data_set_bool(d, "crop_to_bounds", info.crop_to_bounds);

	obs_sceneitem_crop crop;
	obs_sceneitem_get_crop(item, &crop);
	obs_data_set_int(d, "crop_l", crop.left);
	obs_data_set_int(d, "crop_t", crop.top);
	obs_data_set_int(d, "crop_r", crop.right);
	obs_data_set_int(d, "crop_b", crop.bottom);
	return d;
}

void loadItem(obs_scene_t *scene, obs_data_t *d)
{
	OBSSourceAutoRelease src = obs_get_source_by_uuid(obs_data_get_string(d, "uuid"));
	if (!src)
		src = obs_get_source_by_name(obs_data_get_string(d, "name"));
	if (!src)
		return;

	obs_sceneitem_t *item = obs_scene_add(scene, src);
	if (!item)
		return;

	obs_transform_info info = {};
	info.pos.x = float(obs_data_get_double(d, "pos_x"));
	info.pos.y = float(obs_data_get_double(d, "pos_y"));
	info.rot = float(obs_data_get_double(d, "rot"));
	info.scale.x = float(obs_data_get_double(d, "scale_x"));
	info.scale.y = float(obs_data_get_double(d, "scale_y"));
	info.alignment = uint32_t(obs_data_get_int(d, "align"));
	info.bounds_type = obs_bounds_type(obs_data_get_int(d, "bounds_type"));
	info.bounds_alignment = uint32_t(obs_data_get_int(d, "bounds_align"));
	info.bounds.x = float(obs_data_get_double(d, "bounds_x"));
	info.bounds.y = float(obs_data_get_double(d, "bounds_y"));
	info.crop_to_bounds = obs_data_get_bool(d, "crop_to_bounds");
	if (info.scale.x == 0.0f && info.scale.y == 0.0f)
		info.scale = {1.0f, 1.0f};
	obs_sceneitem_set_info2(item, &info);

	obs_sceneitem_crop crop;
	crop.left = int(obs_data_get_int(d, "crop_l"));
	crop.top = int(obs_data_get_int(d, "crop_t"));
	crop.right = int(obs_data_get_int(d, "crop_r"));
	crop.bottom = int(obs_data_get_int(d, "crop_b"));
	obs_sceneitem_set_crop(item, &crop);

	obs_sceneitem_set_visible(item, obs_data_get_bool(d, "visible"));
	obs_sceneitem_set_locked(item, obs_data_get_bool(d, "locked"));
}

} // namespace

SceneModel &SceneModel::get()
{
	static SceneModel model;
	return model;
}

OBSSceneAutoRelease SceneModel::newObsScene(Layout l)
{
	const QString n = QStringLiteral("MB %1 %2")
				  .arg(l == Layout::Horizontal ? QStringLiteral("16x9") : QStringLiteral("9x16"))
				  .arg(++sceneCounter);
	return OBSSceneAutoRelease(obs_scene_create_private(n.toUtf8().constData()));
}

QString SceneModel::name(int index) const
{
	if (index < 0 || index >= count())
		return QString();
	return scenes[size_t(index)]->name;
}

obs_scene_t *SceneModel::scene(int index, Layout l) const
{
	if (index < 0 || index >= count())
		return nullptr;
	return scenes[size_t(index)]->scene[int(l)];
}

void SceneModel::setCurrent(int index, bool animate)
{
	if (index < 0 || index >= count())
		return;
	Engine &e = Engine::get();
	for (int i = 0; i < kLayoutCount; ++i) {
		obs_source_t *tr = e.transition(Layout(i));
		obs_source_t *target = obs_scene_get_source(scenes[size_t(index)]->scene[i]);
		if (!tr)
			continue;
		if (animate && currentIndex >= 0 && currentIndex != index)
			obs_transition_start(tr, OBS_TRANSITION_MODE_AUTO, uint32_t(e.transitionDuration()), target);
		else
			obs_transition_set(tr, target);
	}
	currentIndex = index;
	emit currentChanged(index);
	emit itemsChanged();
}

int SceneModel::addScene(const QString &sceneName)
{
	auto pair = std::make_unique<ScenePair>();
	pair->name = sceneName;
	for (int i = 0; i < kLayoutCount; ++i)
		pair->scene[i] = newObsScene(Layout(i));
	scenes.push_back(std::move(pair));
	emit scenesChanged();
	return count() - 1;
}

void SceneModel::removeScene(int index)
{
	if (index < 0 || index >= count() || count() <= 1)
		return;
	const bool wasCurrent = index == currentIndex;
	scenes.erase(scenes.begin() + index);
	if (wasCurrent) {
		currentIndex = -1;
		setCurrent(qMin(index, count() - 1), false);
	} else if (index < currentIndex) {
		currentIndex--;
	}
	emit scenesChanged();
}

void SceneModel::renameScene(int index, const QString &newName)
{
	if (index < 0 || index >= count() || newName.trimmed().isEmpty())
		return;
	scenes[size_t(index)]->name = newName.trimmed();
	emit scenesChanged();
}

void SceneModel::moveScene(int index, int delta)
{
	const int target = index + delta;
	if (index < 0 || index >= count() || target < 0 || target >= count())
		return;
	std::swap(scenes[size_t(index)], scenes[size_t(target)]);
	if (currentIndex == index)
		currentIndex = target;
	else if (currentIndex == target)
		currentIndex = index;
	emit scenesChanged();
}

QString SceneModel::uniqueSourceName(const QString &base) const
{
	QString n = base.trimmed().isEmpty() ? QStringLiteral("Source") : base.trimmed();
	QString candidate = n;
	for (int i = 2;; ++i) {
		OBSSourceAutoRelease existing = obs_get_source_by_name(candidate.toUtf8().constData());
		if (!existing)
			return candidate;
		candidate = QStringLiteral("%1 %2").arg(n).arg(i);
	}
}

obs_source_t *SceneModel::createSource(const char *id, const QString &sourceName, obs_data_t *settings)
{
	const QString unique = uniqueSourceName(sourceName);
	return obs_source_create(id, unique.toUtf8().constData(), settings, nullptr);
}

void SceneModel::placeItem(obs_sceneitem_t *item, Layout l, Placement placement) const
{
	const QSize c = Engine::get().canvasSize(l);
	const float cx = float(c.width()), cy = float(c.height());
	const bool vertical = l == Layout::Vertical;

	obs_transform_info info = {};
	info.scale = {1.0f, 1.0f};
	info.alignment = OBS_ALIGN_LEFT | OBS_ALIGN_TOP;
	info.bounds_type = OBS_BOUNDS_NONE;
	info.bounds_alignment = OBS_ALIGN_CENTER;
	info.crop_to_bounds = false;

	obs_source_t *src = obs_sceneitem_get_source(item);
	const float sw = float(obs_source_get_width(src));
	const float sh = float(obs_source_get_height(src));

	switch (placement) {
	case Placement::Fit:
		info.bounds_type = OBS_BOUNDS_SCALE_INNER;
		if (vertical) {
			// Top half of the vertical layout, full width.
			info.pos = {0.0f, 0.0f};
			info.bounds = {cx, cy / 2.0f};
		} else {
			info.pos = {0.0f, 0.0f};
			info.bounds = {cx, cy};
		}
		break;
	case Placement::Cover:
		info.bounds_type = OBS_BOUNDS_SCALE_OUTER;
		info.crop_to_bounds = true;
		info.pos = {0.0f, 0.0f};
		info.bounds = {cx, cy};
		break;
	case Placement::Camera:
		if (vertical) {
			info.bounds_type = OBS_BOUNDS_SCALE_OUTER;
			info.crop_to_bounds = true;
			info.pos = {0.0f, cy / 2.0f};
			info.bounds = {cx, cy / 2.0f};
		} else {
			info.bounds_type = OBS_BOUNDS_SCALE_INNER;
			const float w = cx * 0.28f, h = w * 9.0f / 16.0f, margin = cx * 0.02f;
			info.pos = {cx - w - margin, cy - h - margin};
			info.bounds = {w, h};
		}
		break;
	case Placement::Title:
		info.alignment = OBS_ALIGN_TOP;
		info.pos = {cx / 2.0f, vertical ? cy * 0.12f : cy * 0.08f};
		if (sw > cx * 0.9f) {
			info.bounds_type = OBS_BOUNDS_MAX_ONLY;
			info.bounds = {cx * 0.9f, sh > 0 ? sh : cy * 0.2f};
		}
		break;
	case Placement::Banner: {
		info.alignment = OBS_ALIGN_BOTTOM | OBS_ALIGN_LEFT;
		info.pos = {0.0f, vertical ? cy * 0.80f : cy - cy * 0.03f};
		// The scrolling text is as wide as the widest layout; crop the rest.
		obs_sceneitem_crop crop = {0, 0, 0, 0};
		if (sw > cx)
			crop.right = int(sw - cx);
		obs_sceneitem_set_crop(item, &crop);
		break;
	}
	case Placement::ChatBox: {
		info.alignment = OBS_ALIGN_BOTTOM | OBS_ALIGN_LEFT;
		const float margin = cx * 0.03f;
		info.pos = {margin, vertical ? cy * 0.47f : cy - cy * 0.12f};
		if (sw > cx - 2.0f * margin) {
			info.bounds_type = OBS_BOUNDS_SCALE_INNER;
			info.bounds = {cx - 2.0f * margin, sh};
		}
		break;
	}
	case Placement::Pinned: {
		const float margin = cx * 0.03f;
		if (vertical) {
			info.alignment = OBS_ALIGN_TOP;
			info.pos = {cx / 2.0f, cy * 0.30f};
		} else {
			info.pos = {margin, cy * 0.06f};
		}
		if (sw > cx - 2.0f * margin) {
			info.bounds_type = OBS_BOUNDS_SCALE_INNER;
			info.bounds = {cx - 2.0f * margin, sh};
		}
		break;
	}
	case Placement::Center:
		info.alignment = OBS_ALIGN_CENTER;
		info.pos = {cx / 2.0f, cy / 2.0f};
		if (sw > cx || sh > cy) {
			info.bounds_type = OBS_BOUNDS_SCALE_INNER;
			info.bounds = {cx, cy};
		}
		break;
	}
	obs_sceneitem_set_info2(item, &info);
}

void SceneModel::rescale(Layout l, QSize oldSize, QSize newSize)
{
	if (oldSize.isEmpty() || newSize.isEmpty() || oldSize == newSize)
		return;
	struct Factor {
		float x, y;
	} f = {float(newSize.width()) / float(oldSize.width()), float(newSize.height()) / float(oldSize.height())};
	for (const auto &pair : scenes) {
		obs_scene_enum_items(
			pair->scene[int(l)],
			[](obs_scene_t *, obs_sceneitem_t *item, void *p) {
				const auto *fac = static_cast<Factor *>(p);
				obs_transform_info info;
				obs_sceneitem_get_info2(item, &info);
				info.pos.x *= fac->x;
				info.pos.y *= fac->y;
				info.scale.x *= fac->x;
				info.scale.y *= fac->y;
				info.bounds.x *= fac->x;
				info.bounds.y *= fac->y;
				obs_sceneitem_set_info2(item, &info);
				return true;
			},
			&f);
	}
	emit itemsChanged();
}

void SceneModel::addToCurrent(obs_source_t *source, Placement placement)
{
	if (!source || currentIndex < 0)
		return;
	for (int i = 0; i < kLayoutCount; ++i) {
		obs_scene_t *s = currentScene(Layout(i));
		obs_sceneitem_t *item = obs_scene_add(s, source);
		if (!item)
			continue;
		placeItem(item, Layout(i), placement);
		if (placement == Placement::Cover)
			obs_sceneitem_set_order(item, OBS_ORDER_MOVE_BOTTOM);
	}
	emit itemsChanged();
}

void SceneModel::removeFromCurrent(obs_source_t *source)
{
	for (int i = 0; i < kLayoutCount; ++i) {
		obs_sceneitem_t *item = findItem(Layout(i), source);
		if (item)
			obs_sceneitem_remove(item);
	}
	emit itemsChanged();
}

obs_sceneitem_t *SceneModel::findItem(Layout l, obs_source_t *source) const
{
	obs_scene_t *s = currentScene(l);
	if (!s || !source)
		return nullptr;
	struct Ctx {
		obs_source_t *src;
		obs_sceneitem_t *found;
	} ctx = {source, nullptr};
	obs_scene_enum_items(
		s,
		[](obs_scene_t *, obs_sceneitem_t *item, void *p) {
			auto *c = static_cast<Ctx *>(p);
			if (obs_sceneitem_get_source(item) == c->src) {
				c->found = item;
				return false;
			}
			return true;
		},
		&ctx);
	return ctx.found;
}

QVector<OBSSceneItem> SceneModel::items(Layout l) const
{
	QVector<OBSSceneItem> list;
	obs_scene_t *s = currentScene(l);
	if (!s)
		return list;
	obs_scene_enum_items(
		s,
		[](obs_scene_t *, obs_sceneitem_t *item, void *p) {
			static_cast<QVector<OBSSceneItem> *>(p)->prepend(OBSSceneItem(item));
			return true;
		},
		&list);
	return list;
}

void SceneModel::moveItem(obs_source_t *source, int delta)
{
	for (int i = 0; i < kLayoutCount; ++i) {
		obs_sceneitem_t *item = findItem(Layout(i), source);
		if (item)
			obs_sceneitem_set_order(item, delta > 0 ? OBS_ORDER_MOVE_UP : OBS_ORDER_MOVE_DOWN);
	}
	emit itemsChanged();
}

QVector<OBSSource> SceneModel::allSources() const
{
	QVector<OBSSource> list;
	obs_enum_sources(
		[](void *p, obs_source_t *src) {
			if (obs_source_get_type(src) == OBS_SOURCE_TYPE_INPUT)
				static_cast<QVector<OBSSource> *>(p)->append(OBSSource(src));
			return true;
		},
		&list);
	return list;
}

/* ------------------------------------------------------------------------- */
/* Saving and loading                                                        */

obs_data_t *SceneModel::saveToData() const
{
	obs_data_t *root = obs_data_create();
	obs_data_set_int(root, "version", 1);

	OBSDataArrayAutoRelease sources = obs_data_array_create();
	for (const OBSSource &src : allSources()) {
		OBSDataAutoRelease sd = obs_save_source(src);
		obs_data_array_push_back(sources, sd);
	}
	obs_data_set_array(root, "sources", sources);

	OBSDataAutoRelease audio = Engine::get().saveAudio();
	obs_data_set_obj(root, "audio", audio);

	OBSDataArrayAutoRelease sceneArray = obs_data_array_create();
	for (const auto &pair : scenes) {
		OBSDataAutoRelease sd = obs_data_create();
		obs_data_set_string(sd, "name", pair->name.toUtf8().constData());
		for (int i = 0; i < kLayoutCount; ++i) {
			OBSDataArrayAutoRelease itemsArray = obs_data_array_create();
			obs_scene_enum_items(
				pair->scene[i],
				[](obs_scene_t *, obs_sceneitem_t *item, void *p) {
					OBSDataAutoRelease id = saveItem(item);
					obs_data_array_push_back(static_cast<obs_data_array_t *>(p), id);
					return true;
				},
				itemsArray.Get());
			obs_data_set_array(sd, i == 0 ? "items_h" : "items_v", itemsArray);
		}
		obs_data_array_push_back(sceneArray, sd);
	}
	obs_data_set_array(root, "scenes", sceneArray);
	obs_data_set_int(root, "current", currentIndex);
	return root;
}

void SceneModel::save() const
{
	if (!Engine::get().isStarted() || scenes.empty())
		return;
	OBSDataAutoRelease data = saveToData();
	const QByteArray path = AppSettings::scenesFile().toUtf8();
	if (!obs_data_save_json_safe(data, path.constData(), "tmp", "bak"))
		blog(LOG_ERROR, "[MultiBroadcast] Could not save scenes to %s", path.constData());
}

bool SceneModel::exportTo(const QString &file) const
{
	OBSDataAutoRelease data = saveToData();
	return obs_data_save_json_pretty_safe(data, file.toUtf8().constData(), "tmp", "bak");
}

void SceneModel::clear()
{
	for (int i = 0; i < kLayoutCount; ++i) {
		obs_source_t *tr = Engine::get().transition(Layout(i));
		if (tr)
			obs_transition_set(tr, nullptr);
	}
	// Drop every scene item first so all sources get released.
	for (auto &pair : scenes) {
		for (int i = 0; i < kLayoutCount; ++i) {
			obs_scene_enum_items(
				pair->scene[i],
				[](obs_scene_t *, obs_sceneitem_t *item, void *) {
					obs_sceneitem_remove(item);
					return true;
				},
				nullptr);
		}
	}
	scenes.clear();
	currentIndex = -1;
	for (const OBSSource &src : allSources())
		obs_source_remove(src);
}

void SceneModel::loadFrom(obs_data_t *data)
{
	// Sources first (scene items refer to them).
	std::vector<OBSSourceAutoRelease> loaded;
	OBSDataArrayAutoRelease sources = obs_data_get_array(data, "sources");
	for (size_t i = 0, n = obs_data_array_count(sources); i < n; ++i) {
		OBSDataAutoRelease sd = obs_data_array_item(sources, i);
		loaded.emplace_back(obs_load_source(sd));
	}

	OBSDataAutoRelease audio = obs_data_get_obj(data, "audio");
	Engine::get().loadAudio(audio);

	OBSDataArrayAutoRelease sceneArray = obs_data_get_array(data, "scenes");
	for (size_t s = 0, n = obs_data_array_count(sceneArray); s < n; ++s) {
		OBSDataAutoRelease sd = obs_data_array_item(sceneArray, s);
		auto pair = std::make_unique<ScenePair>();
		pair->name = QString::fromUtf8(obs_data_get_string(sd, "name"));
		for (int i = 0; i < kLayoutCount; ++i) {
			pair->scene[i] = newObsScene(Layout(i));
			OBSDataArrayAutoRelease itemsArray = obs_data_get_array(sd, i == 0 ? "items_h" : "items_v");
			for (size_t k = 0, m = obs_data_array_count(itemsArray); k < m; ++k) {
				OBSDataAutoRelease id = obs_data_array_item(itemsArray, k);
				loadItem(pair->scene[i], id);
			}
		}
		scenes.push_back(std::move(pair));
	}
	// `loaded` goes out of scope here: sources not used by any scene are freed.

	int cur = int(obs_data_get_int(data, "current"));
	emit scenesChanged();
	if (!scenes.empty())
		setCurrent(qBound(0, cur, count() - 1), false);
}

void SceneModel::load()
{
	OBSDataAutoRelease data;
	const QString path = AppSettings::scenesFile();
	if (QFile::exists(path))
		data = obs_data_create_from_json_file_safe(path.toUtf8().constData(), "bak");

	if (data && obs_data_get_int(data, "version") >= 1) {
		loadFrom(data);
	}
	if (scenes.empty()) {
		if (!Engine::get().micAudio())
			Engine::get().loadAudio(nullptr);
		createDefaultScenes();
	}
}

bool SceneModel::importFrom(const QString &file)
{
	OBSDataAutoRelease data = obs_data_create_from_json_file(file.toUtf8().constData());
	if (!data || obs_data_get_int(data, "version") < 1)
		return false;
	clear();
	loadFrom(data);
	if (scenes.empty())
		createDefaultScenes();
	save();
	return true;
}

void SceneModel::createDefaultScenes()
{
	// "Starting soon", "Main", "Break", "Ending" with a background and a title.
	struct Def {
		const char *nameKey;
		const char *textKey;
		uint32_t color; // 0xAABBGGRR
	};
	const Def defs[] = {
		{"mb.scene.default.starting", "mb.scene.text.starting", 0xFF4A2A1E},
		{"mb.scene.default.main", nullptr, 0},
		{"mb.scene.default.break", "mb.scene.text.break", 0xFF3B2A4A},
		{"mb.scene.default.ending", "mb.scene.text.ending", 0xFF2A1E4A},
	};

	for (const Def &def : defs) {
		int idx = addScene(T(def.nameKey));
		currentIndex = idx;
		if (def.textKey) {
			OBSSourceAutoRelease bg = SourceFactory::createColor(QStringLiteral("Background"), def.color);
			addToCurrent(bg, Placement::Cover);
			OBSSourceAutoRelease title = SourceFactory::createText(T(def.textKey), T(def.textKey), 110);
			addToCurrent(title, Placement::Center);
			if (strcmp(def.nameKey, "mb.scene.default.starting") == 0) {
				// A 5-minute countdown that starts when this scene is shown.
				OBSSourceAutoRelease timer = SourceFactory::createTimer(T("mb.source.timer"));
				addToCurrent(timer, Placement::Title);
			}
		} else {
			OBSSourceAutoRelease screen = SourceFactory::createScreen(T("mb.source.screen"));
			addToCurrent(screen, Placement::Fit);
		}
	}
	currentIndex = -1;
	setCurrent(1, false); // "Main"
	emit scenesChanged();
	save();
}

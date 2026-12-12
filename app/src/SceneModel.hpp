// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "Engine.hpp"

#include <QObject>
#include <QString>
#include <QVector>

#include <memory>

// How a new source is placed in each layout when it is added to a scene.
enum class Placement {
	Fit,       // whole source visible, centered (screens, windows, pictures)
	Cover,     // fills the whole layout, cropped if needed (backgrounds)
	Camera,    // corner in 16:9, bottom half in 9:16
	Title,     // centered near the top
	Banner,    // across the bottom
	Center,    // natural size, centered
	ChatBox,   // lower left (chat overlay)
	Pinned,    // upper left in 16:9, middle in 9:16 (pinned comment)
};

// A scene is a pair of OBS scenes (16:9 + 9:16) with the same name. Both use
// the same sources, but each layout has its own positions, sizes and crops.
struct ScenePair {
	QString name;
	OBSSceneAutoRelease scene[kLayoutCount];
};

class SceneModel : public QObject {
	Q_OBJECT

public:
	static SceneModel &get();

	void load();  // from %APPDATA%\MultiBroadcast\scenes.json, or default scenes
	void save() const;
	void clear(); // releases everything (before engine shutdown)
	bool exportTo(const QString &file) const;
	bool importFrom(const QString &file);

	int count() const { return int(scenes.size()); }
	QString name(int index) const;
	int current() const { return currentIndex; }
	obs_scene_t *scene(int index, Layout l) const;
	obs_scene_t *currentScene(Layout l) const { return scene(currentIndex, l); }

	void setCurrent(int index, bool animate = true);
	int addScene(const QString &name);
	void removeScene(int index);
	void renameScene(int index, const QString &name);
	void moveScene(int index, int delta);

	// Creates a new (public) source with a unique name. Caller gets a reference.
	obs_source_t *createSource(const char *id, const QString &name, obs_data_t *settings);
	// Adds an existing source to the current scene in both layouts.
	void addToCurrent(obs_source_t *source, Placement placement);
	// Removes a source from the current scene (both layouts).
	void removeFromCurrent(obs_source_t *source);
	// Sources currently used in at least one scene.
	QVector<OBSSource> allSources() const;

	// Items of the current scene for one layout, top-most first.
	QVector<OBSSceneItem> items(Layout l) const;
	obs_sceneitem_t *findItem(Layout l, obs_source_t *source) const;

	// Moves the item for this source up/down in the current scene (both layouts).
	void moveItem(obs_source_t *source, int delta);

	// After a resolution change: scales every item of a layout to the new size.
	void rescale(Layout l, QSize oldSize, QSize newSize);

	void placeItem(obs_sceneitem_t *item, Layout l, Placement placement) const;
	QString uniqueSourceName(const QString &base) const;

	void notifyItemsChanged() { emit itemsChanged(); }

signals:
	void scenesChanged();
	void currentChanged(int index);
	void itemsChanged();

private:
	SceneModel() = default;
	void createDefaultScenes();
	void loadFrom(obs_data_t *data);
	obs_data_t *saveToData() const;
	OBSSceneAutoRelease newObsScene(Layout l);

	std::vector<std::unique_ptr<ScenePair>> scenes;
	int currentIndex = -1;
	mutable int sceneCounter = 0;
};

// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "Engine.hpp"

#include <QWidget>

// Lets Qt signals carry OBS pointers.
Q_DECLARE_OPAQUE_POINTER(obs_source_t *)
Q_DECLARE_OPAQUE_POINTER(obs_sceneitem_t *)

#include <atomic>
#include <mutex>

#include <graphics/vec2.h>

// Live preview of one layout (16:9 or 9:16). Sources can be selected, moved,
// resized (drag a corner) and cropped (Alt + drag a corner) with the mouse.
class PreviewWidget : public QWidget {
	Q_OBJECT

public:
	PreviewWidget(Layout layout, QWidget *parent = nullptr);
	~PreviewWidget() override;

	Layout layout() const { return layout_; }
	void setActive(bool active);
	bool isActive() const { return active_; }

	// Selection by source (the same source has one item per layout).
	void selectSource(obs_source_t *source);
	obs_source_t *selectedSource() const;
	obs_sceneitem_t *selectedItem() const;
	void clearSelection();

	QPaintEngine *paintEngine() const override { return nullptr; }

signals:
	void activated(Layout layout);
	void selectionChanged(obs_source_t *source);
	void itemEdited();
	void contextMenuRequested(obs_source_t *source, const QPoint &globalPos);
	void removeRequested(obs_source_t *source);

protected:
	void showEvent(QShowEvent *e) override;
	void resizeEvent(QResizeEvent *e) override;
	void paintEvent(QPaintEvent *e) override;
	void mousePressEvent(QMouseEvent *e) override;
	void mouseMoveEvent(QMouseEvent *e) override;
	void mouseReleaseEvent(QMouseEvent *e) override;
	void keyPressEvent(QKeyEvent *e) override;
	void focusInEvent(QFocusEvent *e) override;

private:
	enum class Drag { None, Move, Resize, Crop };

	static void drawCallback(void *param, uint32_t cx, uint32_t cy);
	void draw(uint32_t cx, uint32_t cy);
	void drawSelection(obs_sceneitem_t *item, float handleSize);
	void createDisplay();
	vec2 toCanvas(const QPointF &widgetPos) const;
	obs_sceneitem_t *itemAt(const vec2 &p) const;
	int handleAt(obs_sceneitem_t *item, const vec2 &p) const; // 0..3 = TL, TR, BL, BR; -1 none
	void normalizeForEditing(obs_sceneitem_t *item);
	void setSelectedItem(obs_sceneitem_t *item);

	Layout layout_;
	bool active_ = false;
	obs_display_t *display = nullptr;

	mutable std::mutex selMutex;
	OBSSceneItem selected;

	// Mapping from widget pixels to canvas pixels (updated on every frame).
	std::atomic<float> viewScale{1.0f};
	std::atomic<float> viewX{0.0f};
	std::atomic<float> viewY{0.0f};

	Drag drag = Drag::None;
	int dragHandle = -1;
	vec2 dragStart = {};
	vec2 itemStartPos = {};
	vec2 boxStartTL = {}, boxStartBR = {};
	struct {
		int left, top, right, bottom;
	} cropStart = {};
	float cropScaleX = 1.0f, cropScaleY = 1.0f;
};

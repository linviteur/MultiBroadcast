// SPDX-License-Identifier: GPL-2.0-or-later
#include "PreviewWidget.hpp"
#include "SceneModel.hpp"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTimer>
#include <QWindow>

#include <cmath>

#include <graphics/matrix4.h>
#include <graphics/vec3.h>
#include <graphics/vec4.h>

namespace {

constexpr uint32_t kBackground = 0x0E0D0B; // 0xBBGGRR, very dark
constexpr float kHandlePx = 9.0f;          // handle size on screen (device pixels)

void boxCorners(obs_sceneitem_t *item, vec2 out[4])
{
	matrix4 m;
	obs_sceneitem_get_box_transform(item, &m);
	const float pts[4][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}};
	for (int i = 0; i < 4; ++i) {
		vec3 in, res;
		vec3_set(&in, pts[i][0], pts[i][1], 0.0f);
		vec3_transform(&res, &in, &m);
		out[i].x = res.x;
		out[i].y = res.y;
	}
}

bool pointInItem(obs_sceneitem_t *item, const vec2 &p)
{
	matrix4 m, inv;
	obs_sceneitem_get_box_transform(item, &m);
	if (!matrix4_inv(&inv, &m))
		return false;
	vec3 in, res;
	vec3_set(&in, p.x, p.y, 0.0f);
	vec3_transform(&res, &in, &inv);
	return res.x >= 0.0f && res.x <= 1.0f && res.y >= 0.0f && res.y <= 1.0f;
}

void solidColor(float r, float g, float b, float a)
{
	gs_effect_t *solid = obs_get_base_effect(OBS_EFFECT_SOLID);
	gs_eparam_t *color = gs_effect_get_param_by_name(solid, "color");
	vec4 c;
	vec4_set(&c, r, g, b, a);
	gs_effect_set_vec4(color, &c);
}

} // namespace

PreviewWidget::PreviewWidget(Layout layout, QWidget *parent) : QWidget(parent), layout_(layout)
{
	setAttribute(Qt::WA_PaintOnScreen);
	setAttribute(Qt::WA_StaticContents);
	setAttribute(Qt::WA_NoSystemBackground);
	setAttribute(Qt::WA_OpaquePaintEvent);
	setAttribute(Qt::WA_DontCreateNativeAncestors);
	setAttribute(Qt::WA_NativeWindow);
	setMouseTracking(true);
	setFocusPolicy(Qt::ClickFocus);
	setMinimumSize(160, 160);
}

PreviewWidget::~PreviewWidget()
{
	if (display) {
		obs_display_remove_draw_callback(display, drawCallback, this);
		obs_display_destroy(display);
		display = nullptr;
	}
}

void PreviewWidget::setActive(bool active)
{
	active_ = active;
}

/* ------------------------------------------------------------------------- */
/* Display                                                                   */

void PreviewWidget::createDisplay()
{
	if (display || !Engine::get().isStarted() || !isVisible())
		return;

	const qreal dpr = devicePixelRatioF();
	gs_init_data info = {};
	info.cx = uint32_t(width() * dpr);
	info.cy = uint32_t(height() * dpr);
	info.format = GS_BGRA;
	info.zsformat = GS_ZS_NONE;
#ifdef _WIN32
	info.window.hwnd = reinterpret_cast<void *>(winId());
#elif defined(__linux__)
	info.window.id = uint32_t(winId());
	info.window.display = nullptr;
#endif

	display = obs_display_create(&info, kBackground);
	if (display)
		obs_display_add_draw_callback(display, drawCallback, this);
}

void PreviewWidget::showEvent(QShowEvent *e)
{
	QWidget::showEvent(e);
	QTimer::singleShot(0, this, [this]() { createDisplay(); });
}

void PreviewWidget::resizeEvent(QResizeEvent *e)
{
	QWidget::resizeEvent(e);
	if (!display) {
		createDisplay();
		return;
	}
	const qreal dpr = devicePixelRatioF();
	obs_display_resize(display, uint32_t(width() * dpr), uint32_t(height() * dpr));
}

void PreviewWidget::paintEvent(QPaintEvent *)
{
	if (!display)
		createDisplay();
}

void PreviewWidget::drawCallback(void *param, uint32_t cx, uint32_t cy)
{
	static_cast<PreviewWidget *>(param)->draw(cx, cy);
}

void PreviewWidget::draw(uint32_t cx, uint32_t cy)
{
	Engine &e = Engine::get();
	obs_canvas_t *canvas = e.canvas(layout_);
	if (!canvas)
		return;
	obs_video_info ovi = {};
	if (!obs_canvas_get_video_info(canvas, &ovi) || !ovi.base_width || !ovi.base_height)
		return;

	const float cw = float(ovi.base_width), ch = float(ovi.base_height);
	const float scale = std::min(float(cx) / cw, float(cy) / ch);
	const int vw = int(cw * scale), vh = int(ch * scale);
	const int vx = (int(cx) - vw) / 2, vy = (int(cy) - vh) / 2;
	viewScale = scale;
	viewX = float(vx);
	viewY = float(vy);

	gs_viewport_push();
	gs_projection_push();
	gs_ortho(0.0f, cw, 0.0f, ch, -100.0f, 100.0f);
	gs_set_viewport(vx, vy, vw, vh);

	obs_canvas_render(canvas);

	OBSSceneItem sel;
	{
		std::lock_guard<std::mutex> lock(selMutex);
		sel = selected;
	}
	if (sel && obs_sceneitem_visible(sel))
		drawSelection(sel, kHandlePx / scale);

	gs_projection_pop();
	gs_viewport_pop();
}

void PreviewWidget::drawSelection(obs_sceneitem_t *item, float handleSize)
{
	vec2 c[4];
	boxCorners(item, c);

	gs_effect_t *solid = obs_get_base_effect(OBS_EFFECT_SOLID);
	solidColor(0.24f, 0.49f, 1.0f, 1.0f);
	while (gs_effect_loop(solid, "Solid")) {
		// Outline (drawn twice, 1 px apart, so it is easy to see)
		for (int pass = 0; pass < 2; ++pass) {
			const float o = pass * handleSize / kHandlePx;
			gs_render_start(true);
			gs_vertex2f(c[0].x + o, c[0].y + o);
			gs_vertex2f(c[1].x - o, c[1].y + o);
			gs_vertex2f(c[3].x - o, c[3].y - o);
			gs_vertex2f(c[2].x + o, c[2].y - o);
			gs_vertex2f(c[0].x + o, c[0].y + o);
			gs_render_stop(GS_LINESTRIP);
		}
		// Corner handles
		const float h = handleSize / 2.0f;
		for (int i = 0; i < 4; ++i) {
			gs_render_start(true);
			gs_vertex2f(c[i].x - h, c[i].y - h);
			gs_vertex2f(c[i].x + h, c[i].y - h);
			gs_vertex2f(c[i].x - h, c[i].y + h);
			gs_vertex2f(c[i].x + h, c[i].y + h);
			gs_render_stop(GS_TRISTRIP);
		}
	}
}

/* ------------------------------------------------------------------------- */
/* Selection                                                                 */

void PreviewWidget::setSelectedItem(obs_sceneitem_t *item)
{
	{
		std::lock_guard<std::mutex> lock(selMutex);
		if (selected.Get() == item)
			return;
		selected = item;
	}
	emit selectionChanged(item ? obs_sceneitem_get_source(item) : nullptr);
}

void PreviewWidget::selectSource(obs_source_t *source)
{
	obs_sceneitem_t *item = source ? SceneModel::get().findItem(layout_, source) : nullptr;
	std::lock_guard<std::mutex> lock(selMutex);
	selected = item;
}

void PreviewWidget::clearSelection()
{
	std::lock_guard<std::mutex> lock(selMutex);
	selected = nullptr;
}

obs_source_t *PreviewWidget::selectedSource() const
{
	std::lock_guard<std::mutex> lock(selMutex);
	return selected ? obs_sceneitem_get_source(selected) : nullptr;
}

obs_sceneitem_t *PreviewWidget::selectedItem() const
{
	std::lock_guard<std::mutex> lock(selMutex);
	return selected;
}

/* ------------------------------------------------------------------------- */
/* Mouse editing                                                             */

vec2 PreviewWidget::toCanvas(const QPointF &pos) const
{
	const qreal dpr = devicePixelRatioF();
	const float s = viewScale;
	vec2 p;
	p.x = (float(pos.x() * dpr) - viewX) / (s > 0 ? s : 1.0f);
	p.y = (float(pos.y() * dpr) - viewY) / (s > 0 ? s : 1.0f);
	return p;
}

obs_sceneitem_t *PreviewWidget::itemAt(const vec2 &p) const
{
	for (const OBSSceneItem &item : SceneModel::get().items(layout_)) {
		if (!obs_sceneitem_visible(item) || obs_sceneitem_locked(item))
			continue;
		if (pointInItem(item, p))
			return item;
	}
	return nullptr;
}

int PreviewWidget::handleAt(obs_sceneitem_t *item, const vec2 &p) const
{
	if (!item)
		return -1;
	vec2 c[4];
	boxCorners(item, c);
	const float tol = (kHandlePx * 1.5f) / viewScale;
	for (int i = 0; i < 4; ++i)
		if (std::fabs(p.x - c[i].x) <= tol && std::fabs(p.y - c[i].y) <= tol)
			return i;
	return -1;
}

void PreviewWidget::normalizeForEditing(obs_sceneitem_t *item)
{
	// Make the item top-left aligned so its position is its top-left corner.
	obs_transform_info info;
	obs_sceneitem_get_info2(item, &info);
	if (info.rot != 0.0f || info.alignment == (OBS_ALIGN_LEFT | OBS_ALIGN_TOP))
		return;
	vec2 c[4];
	boxCorners(item, c);
	info.alignment = OBS_ALIGN_LEFT | OBS_ALIGN_TOP;
	info.pos.x = std::min(c[0].x, c[3].x);
	info.pos.y = std::min(c[0].y, c[3].y);
	obs_sceneitem_set_info2(item, &info);
}

void PreviewWidget::mousePressEvent(QMouseEvent *e)
{
	setFocus();
	emit activated(layout_);
	const vec2 p = toCanvas(e->position());

	if (e->button() == Qt::RightButton) {
		obs_sceneitem_t *hit = itemAt(p);
		setSelectedItem(hit);
		emit contextMenuRequested(hit ? obs_sceneitem_get_source(hit) : nullptr, e->globalPosition().toPoint());
		return;
	}
	if (e->button() != Qt::LeftButton)
		return;

	obs_sceneitem_t *sel = selectedItem();
	int handle = handleAt(sel, p);
	if (handle < 0) {
		sel = itemAt(p);
		setSelectedItem(sel);
	}
	if (!sel) {
		drag = Drag::None;
		return;
	}

	normalizeForEditing(sel);
	obs_transform_info info;
	obs_sceneitem_get_info2(sel, &info);
	vec2 c[4];
	boxCorners(sel, c);
	dragStart = p;
	itemStartPos = info.pos;
	boxStartTL = c[0];
	boxStartBR = c[3];
	obs_sceneitem_crop crop;
	obs_sceneitem_get_crop(sel, &crop);
	cropStart = {crop.left, crop.top, crop.right, crop.bottom};

	obs_source_t *src = obs_sceneitem_get_source(sel);
	const float baseW = float(int(obs_source_get_width(src)) - crop.left - crop.right);
	const float baseH = float(int(obs_source_get_height(src)) - crop.top - crop.bottom);
	const float boxW = std::fabs(c[3].x - c[0].x), boxH = std::fabs(c[3].y - c[0].y);
	cropScaleX = boxW > 0 ? baseW / boxW : 1.0f;
	cropScaleY = boxH > 0 ? baseH / boxH : 1.0f;

	const bool rotated = info.rot != 0.0f;
	if (handle >= 0 && !rotated) {
		dragHandle = handle;
		drag = (e->modifiers() & Qt::AltModifier) ? Drag::Crop : Drag::Resize;
	} else {
		drag = Drag::Move;
	}
}

void PreviewWidget::mouseMoveEvent(QMouseEvent *e)
{
	const vec2 p = toCanvas(e->position());
	obs_sceneitem_t *sel = selectedItem();

	if (drag == Drag::None || !sel) {
		// Cursor feedback
		int h = handleAt(sel, p);
		if (h == 0 || h == 3)
			setCursor(Qt::SizeFDiagCursor);
		else if (h == 1 || h == 2)
			setCursor(Qt::SizeBDiagCursor);
		else if (itemAt(p))
			setCursor(Qt::SizeAllCursor);
		else
			unsetCursor();
		return;
	}

	const QSize cs = Engine::get().canvasSize(layout_);
	const float cw = float(cs.width()), ch = float(cs.height());
	const float dx = p.x - dragStart.x, dy = p.y - dragStart.y;
	obs_transform_info info;
	obs_sceneitem_get_info2(sel, &info);

	if (drag == Drag::Move) {
		float nx = itemStartPos.x + dx, ny = itemStartPos.y + dy;
		// Snap edges and centre to the canvas edges and centre.
		if (!(e->modifiers() & Qt::ControlModifier) && info.rot == 0.0f) {
			const float w = std::fabs(boxStartBR.x - boxStartTL.x), h = std::fabs(boxStartBR.y - boxStartTL.y);
			const float snap = 10.0f / viewScale;
			auto snapAxis = [snap](float v, float size, float canvas) {
				const float candidates[3][2] = {{0.0f, 0.0f}, {canvas - size, 0.0f}, {(canvas - size) / 2.0f, 0.0f}};
				for (const auto &c : candidates)
					if (std::fabs(v - c[0]) < snap)
						return c[0];
				return v;
			};
			nx = snapAxis(nx, w, cw);
			ny = snapAxis(ny, h, ch);
		}
		info.pos.x = nx;
		info.pos.y = ny;
		obs_sceneitem_set_info2(sel, &info);
	} else if (drag == Drag::Resize) {
		const bool left = dragHandle == 0 || dragHandle == 2;
		const bool top = dragHandle == 0 || dragHandle == 1;
		const vec2 anchor = {left ? boxStartBR.x : boxStartTL.x, top ? boxStartBR.y : boxStartTL.y};
		float w = std::max(8.0f, std::fabs(p.x - anchor.x));
		float h = std::max(8.0f, std::fabs(p.y - anchor.y));
		const float startW = std::fabs(boxStartBR.x - boxStartTL.x), startH = std::fabs(boxStartBR.y - boxStartTL.y);
		if (!(e->modifiers() & Qt::ShiftModifier) && startW > 0 && startH > 0) {
			const float ratio = startW / startH;
			if (w / h > ratio)
				w = h * ratio;
			else
				h = w / ratio;
		}
		info.pos.x = left ? anchor.x - w : anchor.x;
		info.pos.y = top ? anchor.y - h : anchor.y;
		if (info.bounds_type != OBS_BOUNDS_NONE) {
			info.bounds.x = w;
			info.bounds.y = h;
		} else {
			obs_source_t *src = obs_sceneitem_get_source(sel);
			obs_sceneitem_crop crop;
			obs_sceneitem_get_crop(sel, &crop);
			const float baseW = float(int(obs_source_get_width(src)) - crop.left - crop.right);
			const float baseH = float(int(obs_source_get_height(src)) - crop.top - crop.bottom);
			if (baseW > 0 && baseH > 0) {
				info.scale.x = w / baseW;
				info.scale.y = h / baseH;
			}
		}
		obs_sceneitem_set_info2(sel, &info);
	} else if (drag == Drag::Crop) {
		obs_source_t *src = obs_sceneitem_get_source(sel);
		const int sw = int(obs_source_get_width(src)), sh = int(obs_source_get_height(src));
		obs_sceneitem_crop crop = {cropStart.left, cropStart.top, cropStart.right, cropStart.bottom};
		const bool left = dragHandle == 0 || dragHandle == 2;
		const bool top = dragHandle == 0 || dragHandle == 1;
		const bool hasBounds = info.bounds_type != OBS_BOUNDS_NONE;
		if (left) {
			crop.left = std::max(0, cropStart.left + int(dx * cropScaleX));
			crop.left = std::min(crop.left, sw - crop.right - 8);
			if (!hasBounds)
				info.pos.x = itemStartPos.x + float(crop.left - cropStart.left) / cropScaleX;
		} else {
			crop.right = std::max(0, cropStart.right - int(dx * cropScaleX));
			crop.right = std::min(crop.right, sw - crop.left - 8);
		}
		if (top) {
			crop.top = std::max(0, cropStart.top + int(dy * cropScaleY));
			crop.top = std::min(crop.top, sh - crop.bottom - 8);
			if (!hasBounds)
				info.pos.y = itemStartPos.y + float(crop.top - cropStart.top) / cropScaleY;
		} else {
			crop.bottom = std::max(0, cropStart.bottom - int(dy * cropScaleY));
			crop.bottom = std::min(crop.bottom, sh - crop.top - 8);
		}
		obs_sceneitem_set_crop(sel, &crop);
		obs_sceneitem_set_info2(sel, &info);
	}
}

void PreviewWidget::mouseReleaseEvent(QMouseEvent *)
{
	if (drag != Drag::None) {
		drag = Drag::None;
		dragHandle = -1;
		emit itemEdited();
	}
}

void PreviewWidget::keyPressEvent(QKeyEvent *e)
{
	obs_sceneitem_t *sel = selectedItem();
	if (!sel) {
		QWidget::keyPressEvent(e);
		return;
	}
	const float step = (e->modifiers() & Qt::ShiftModifier) ? 10.0f : 1.0f;
	obs_transform_info info;
	obs_sceneitem_get_info2(sel, &info);
	switch (e->key()) {
	case Qt::Key_Left:
		info.pos.x -= step;
		break;
	case Qt::Key_Right:
		info.pos.x += step;
		break;
	case Qt::Key_Up:
		info.pos.y -= step;
		break;
	case Qt::Key_Down:
		info.pos.y += step;
		break;
	case Qt::Key_Delete:
		emit removeRequested(obs_sceneitem_get_source(sel));
		return;
	default:
		QWidget::keyPressEvent(e);
		return;
	}
	obs_sceneitem_set_info2(sel, &info);
	emit itemEdited();
}

void PreviewWidget::focusInEvent(QFocusEvent *e)
{
	QWidget::focusInEvent(e);
	emit activated(layout_);
}

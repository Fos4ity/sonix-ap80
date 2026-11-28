#include "motion.h"

#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/config.h"

static int motion_cached = -1; // -1: not read from the config yet

bool motion_enabled(void) {
	if (motion_cached < 0) {
		motion_cached = config_get_bool("ui", "animations", true) ? 1 : 0;
	}
	return motion_cached != 0;
}

void motion_set_enabled(bool on) {
	motion_cached = on ? 1 : 0;
	config_set_bool("ui", "animations", on);
	config_save();
}

// The same arithmetic as LVGL's own eases, which keep theirs static.
static int32_t bezier_path(const lv_anim_t *a, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
	if (a->duration == 0) {
		return a->end_value;
	}
	int32_t t = lv_map(a->act_time, 0, a->duration, 0, LV_BEZIER_VAL_MAX);
	int32_t step = lv_cubic_bezier(t, x1, y1, x2, y2);
	int64_t value = (int64_t)step * (a->end_value - a->start_value);
	value >>= LV_BEZIER_VAL_SHIFT;
	return (int32_t)value + a->start_value;
}

// A long, soft ease-out (an "ease-out quint"): most of the way in the first
// third, then a slow glide into place. Reads as a page with a little weight.
static int32_t page_path(const lv_anim_t *a) {
	return bezier_path(a, LV_BEZIER_VAL_FLOAT(0.22), LV_BEZIER_VAL_FLOAT(1), LV_BEZIER_VAL_FLOAT(0.36),
					   LV_BEZIER_VAL_FLOAT(1));
}

int32_t motion_path_settle(const lv_anim_t *a) {
	// Past the end by about six per cent and back: enough to be felt, not
	// enough to look like a spring.
	return bezier_path(a, LV_BEZIER_VAL_FLOAT(0.3), LV_BEZIER_VAL_FLOAT(1.25), LV_BEZIER_VAL_FLOAT(0.5),
					   LV_BEZIER_VAL_FLOAT(1));
}

static void page_x_cb(void *var, int32_t v) {
	lv_obj_set_x((lv_obj_t *)var, v);
	back_btn_translate(v);
}

static void page_done_cb(lv_anim_t *a) {
	lv_obj_set_x((lv_obj_t *)a->var, 0);
	back_btn_translate(0);
}

void motion_page_enter(lv_obj_t *screen, int dir) {
	if (!screen || !motion_enabled() || dir == 0) {
		return;
	}
	// The strip the page uncovers while it glides shows the bottom layer;
	// painted the page colour, the page simply seems to move.
	lv_obj_t *bottom = lv_layer_bottom();
	lv_obj_set_style_bg_color(bottom, theme()->screen_bg, 0);
	lv_obj_set_style_bg_opa(bottom, LV_OPA_COVER, 0);

	lv_anim_delete(screen, page_x_cb);
	int32_t from = dir > 0 ? MOTION_PAGE_SHIFT : -MOTION_PAGE_SHIFT;
	lv_obj_set_x(screen, from);
	back_btn_translate(from);

	lv_anim_t a;
	lv_anim_init(&a);
	lv_anim_set_var(&a, screen);
	lv_anim_set_exec_cb(&a, page_x_cb);
	lv_anim_set_values(&a, from, 0);
	lv_anim_set_duration(&a, MOTION_PAGE_MS);
	lv_anim_set_path_cb(&a, page_path);
	lv_anim_set_completed_cb(&a, page_done_cb);
	lv_anim_start(&a);
}

void motion_page_settle(lv_obj_t *screen) {
	if (screen && lv_anim_get(screen, page_x_cb)) {
		lv_anim_delete(screen, page_x_cb);
		lv_obj_set_x(screen, 0);
		back_btn_translate(0);
	}
}

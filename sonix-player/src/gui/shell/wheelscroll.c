#include "wheelscroll.h"

#include "lvgl/lvgl.h"

#include "src/gui/nowplaying/coverflow.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/shell/gui.h"
#include "src/gui/shell/motion.h"
#include "src/gui/shell/quickpanel.h"
#include "src/system/device/power.h"
#include "src/system/gearboy/gearboy.h"

// Notches closer together than this are a quick turn, and each one adds to the
// run that makes the steps longer; a pause of RUN_END_MS ends the run.
#define RUN_GAP_MS 150
#define RUN_END_MS 350

// A turn that was scrolling does not become a volume change because a notice
// came up over the list or the page changed under it: until the wheel has
// rested this long it does nothing there.
#define SCROLL_HOLD_MS 1000

// The first notches of a run move one row each, so a short flick stays exact.
#define RUN_FREE 4

// The longest step, in rows: a list of ROWS_PER_STEP rows is worth one row of
// it, between the two limits.
#define ROWS_PER_STEP 40
#define STEP_ROWS_MIN 3
#define STEP_ROWS_MAX 25

// What counts as a row when looking for the height of one.
#define ROW_MIN_PX 28
#define ROW_SEARCH_DEPTH 4

// Less room than this is rounding in a layout, not a list.
#define SCROLL_MIN_PX 8

#define GLIDE_MS 140

static int run;
static bool run_up;
static uint32_t last_turn;
static bool was_scrolling;

// Where the glide in progress is heading, so quick notches add up instead of
// each one starting from wherever the picture happens to be.
static const lv_obj_t *glide_obj; // compared, never read through
static int32_t glide_target;

static bool finger_down(void) {
	for (lv_indev_t *indev = lv_indev_get_next(NULL); indev; indev = lv_indev_get_next(indev)) {
		if (lv_indev_get_type(indev) == LV_INDEV_TYPE_POINTER && lv_indev_get_state(indev) == LV_INDEV_STATE_PRESSED) {
			return true;
		}
	}
	return false;
}

static int32_t room_above(lv_obj_t *obj) { return LV_MAX(lv_obj_get_scroll_top(obj), 0); }
static int32_t room_below(lv_obj_t *obj) { return LV_MAX(lv_obj_get_scroll_bottom(obj), 0); }

static bool scrolls_vertically(lv_obj_t *obj) {
	if (!lv_obj_is_scrollable(obj) || !(lv_obj_get_scroll_dir(obj) & LV_DIR_VER)) {
		return false;
	}
	if (lv_obj_check_type(obj, &lv_textarea_class) || lv_obj_check_type(obj, &lv_roller_class)) {
		return false;
	}
	return room_above(obj) + room_below(obj) >= SCROLL_MIN_PX;
}

// The part of `obj` that shows inside `clip`; false when none of it does.
static bool visible_part(const lv_obj_t *obj, const lv_area_t *clip, lv_area_t *out) {
	lv_area_t coords;
	lv_obj_get_coords(obj, &coords);
	out->x1 = LV_MAX(coords.x1, clip->x1);
	out->y1 = LV_MAX(coords.y1, clip->y1);
	out->x2 = LV_MIN(coords.x2, clip->x2);
	out->y2 = LV_MIN(coords.y2, clip->y2);
	return out->x1 <= out->x2 && out->y1 <= out->y2;
}

static int32_t area_size(const lv_area_t *area) { return lv_area_get_width(area) * lv_area_get_height(area); }

// The largest list showing under `obj`, itself included.
static void find_list(lv_obj_t *obj, const lv_area_t *clip, lv_obj_t **best, int32_t *best_size) {
	lv_area_t part;
	if (lv_obj_is_hidden(obj) || !visible_part(obj, clip, &part)) {
		return;
	}
	if (area_size(&part) > *best_size && scrolls_vertically(obj)) {
		*best = obj;
		*best_size = area_size(&part);
	}
	uint32_t count = lv_obj_get_child_count(obj);
	for (uint32_t i = 0; i < count; i++) {
		find_list(lv_obj_get_child(obj, (int32_t)i), &part, best, best_size);
	}
}

static lv_obj_t *list_in(lv_obj_t *root) {
	lv_display_t *disp = lv_display_get_default();
	lv_area_t screen = {0, 0, lv_display_get_horizontal_resolution(disp) - 1, lv_display_get_vertical_resolution(disp) - 1};
	lv_obj_t *best = NULL;
	int32_t best_size = 0;
	find_list(root, &screen, &best, &best_size);
	return best;
}

// What is in front: the topmost thing on the top layer that takes the touch of
// at least half the screen (a dialog's veil, the player), or else the page.
static lv_obj_t *front(void) {
	lv_display_t *disp = lv_display_get_default();
	lv_area_t screen = {0, 0, lv_display_get_horizontal_resolution(disp) - 1, lv_display_get_vertical_resolution(disp) - 1};
	lv_obj_t *layer = lv_layer_top();
	for (int32_t i = (int32_t)lv_obj_get_child_count(layer) - 1; i >= 0; i--) {
		lv_obj_t *obj = lv_obj_get_child(layer, i);
		lv_area_t part;
		if (lv_obj_is_hidden(obj) || !lv_obj_is_clickable(obj)) {
			continue;
		}
		if (visible_part(obj, &screen, &part) && area_size(&part) >= area_size(&screen) / 2) {
			return obj;
		}
	}
	return lv_screen_active();
}

// The distance from one row to the next: the first thing in view that can be
// tapped and has the size of a row, and the next one under it. 0 for none.
static int32_t row_pitch(lv_obj_t *obj, const lv_area_t *view, int depth) {
	uint32_t count = lv_obj_get_child_count(obj);
	for (uint32_t i = 0; i < count; i++) {
		lv_obj_t *row = lv_obj_get_child(obj, (int32_t)i);
		lv_area_t at, part;
		if (lv_obj_is_hidden(row) || !visible_part(row, view, &part)) {
			continue;
		}
		lv_obj_get_coords(row, &at);
		int32_t height = lv_area_get_height(&at);
		if (lv_obj_is_clickable(row) && height >= ROW_MIN_PX && height <= lv_area_get_height(view) / 2) {
			int32_t pitch = height;
			int32_t nearest = height + height / 2;
			for (uint32_t k = 0; k < count; k++) {
				lv_obj_t *next = lv_obj_get_child(obj, (int32_t)k);
				if (lv_obj_is_hidden(next)) {
					continue;
				}
				lv_area_t below;
				lv_obj_get_coords(next, &below);
				int32_t step = below.y1 - at.y1;
				if (step >= height && step < nearest) {
					nearest = step;
					pitch = step;
				}
			}
			return pitch;
		}
		if (depth > 1) {
			int32_t inner = row_pitch(row, view, depth - 1);
			if (inner > 0) {
				return inner;
			}
		}
	}
	return 0;
}

// How many rows this notch is worth, in a list of `rows`.
static int step_rows(int32_t rows) {
	int longest = (int)LV_CLAMP(STEP_ROWS_MIN, rows / ROWS_PER_STEP, STEP_ROWS_MAX);
	int step = run > RUN_FREE ? 1 + run - RUN_FREE : 1;
	return step < longest ? step : longest;
}

static void run_update(bool up) {
	uint32_t gap = lv_tick_elaps(last_turn);
	last_turn = lv_tick_get();
	was_scrolling = true;
	if (up != run_up || gap > RUN_END_MS) {
		run = 0;
	} else if (gap <= RUN_GAP_MS) {
		run++;
	} else {
		run /= 2;
	}
	run_up = up;
}

static void glide_cb(void *obj, int32_t y) {
	if (finger_down()) {
		// The list is the finger's now.
		glide_obj = NULL;
		lv_anim_delete(obj, glide_cb);
		return;
	}
	lv_obj_scroll_to_y(obj, y, LV_ANIM_OFF);
}

static void glide_done_cb(lv_anim_t *a) {
	(void)a;
	glide_obj = NULL;
}

static void scroll_list(lv_obj_t *list, bool up) {
	lv_area_t view;
	lv_obj_get_coords(list, &view);
	int32_t pitch = row_pitch(list, &view, ROW_SEARCH_DEPTH);
	if (pitch <= 0) {
		pitch = lv_area_get_height(&view) / 8; // plain text: no rows to go by
	}

	int32_t now = lv_obj_get_scroll_y(list);
	int32_t top = now - room_above(list);
	int32_t bottom = now + room_below(list);
	int32_t step = pitch * step_rows((bottom - top + lv_area_get_height(&view)) / LV_MAX(pitch, 1));

	bool gliding = glide_obj == list && lv_anim_get(list, glide_cb) != NULL;
	int32_t target = (gliding ? glide_target : now) + (up ? -step : step);
	target = LV_CLAMP(top, target, bottom);

	lv_obj_stop_scroll_anim(list); // the tail of a flick
	if (target == now) {
		lv_anim_delete(list, glide_cb);
		glide_obj = NULL;
		return;
	}
	if (!motion_enabled()) {
		lv_obj_scroll_to_y(list, target, LV_ANIM_OFF);
		return;
	}

	glide_obj = list;
	glide_target = target;
	lv_anim_t a;
	lv_anim_init(&a);
	lv_anim_set_var(&a, list);
	lv_anim_set_exec_cb(&a, glide_cb);
	lv_anim_set_values(&a, now, target);
	lv_anim_set_duration(&a, GLIDE_MS);
	lv_anim_set_path_cb(&a, motion_path_quad_out);
	lv_anim_set_completed_cb(&a, glide_done_cb);
	lv_anim_start(&a);
}

// Nothing to scroll here: the notch is the volume's, unless it is still part of
// a turn that was scrolling.
static bool nothing_to_scroll(void) {
	if (was_scrolling && lv_tick_elaps(last_turn) < SCROLL_HOLD_MS) {
		last_turn = lv_tick_get();
		return true;
	}
	was_scrolling = false;
	return false;
}

bool wheelscroll_turn(bool up) {
	if (quickpanel_is_open() || (gearboy_running() && !gearboy_paused())) {
		return false;
	}
	lv_obj_t *page = front();
	if (page == player_screen || (page == lv_screen_active() && player_sheet_is_open())) {
		return false;
	}

	// Turned round, the player has its wheel on the other side and the other way
	// up: the list follows the hand.
	if (display_get_rotated()) {
		up = !up;
	}

	lv_obj_t *list = list_in(page);
	if (!list) {
		// The album carousel moves its records itself.
		if (!coverflow_owns(page)) {
			return nothing_to_scroll();
		}
		if (!finger_down()) {
			run_update(up);
			coverflow_step((up ? -1 : 1) * (run > RUN_FREE ? 2 : 1));
		}
		return true;
	}
	if (finger_down()) {
		return true;
	}
	run_update(up);
	scroll_list(list, up);
	return true;
}

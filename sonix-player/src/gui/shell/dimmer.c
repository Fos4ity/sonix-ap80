#include "dimmer.h"

#include <stdio.h>

#include "lvgl/lvgl.h"

#include "src/system/core/lang.h"
#include "src/system/core/config.h"
#include "src/system/device/power.h"

// The darkest the veil gets, at extra dim 100. Kept short of black so the
// screen stays readable at the far left of the slider.
#define DIM_MAX_OPA 210
// Share of the slider track given to the extra dim, as a fraction of the
// backlight's range (1/3 of it = a quarter of the whole track).
#define DIM_TRACK_DIVISOR 3
#define DIM_TRACK_MIN 10

static lv_obj_t *veil;
static int level;

static void apply(void) {
	if (level <= 0) {
		if (veil) {
			lv_obj_set_hidden(veil, true);
		}
		return;
	}
	if (!veil) {
		veil = lv_obj_create(lv_layer_sys());
		lv_obj_remove_style_all(veil);
		lv_obj_set_size(veil, lv_pct(100), lv_pct(100));
		lv_obj_set_style_bg_color(veil, lv_color_black(), 0);
		lv_obj_set_clickable(veil, false);
		lv_obj_set_scrollable(veil, false);
		lv_obj_set_ignore_layout(veil, true);
	}
	// Gamma-ish: the eye notices the first steps of darkening most, so the
	// veil grows faster towards the dark end.
	int opa = DIM_MAX_OPA * level * (level + 100) / 20000;
	lv_obj_set_style_bg_opa(veil, (lv_opa_t)opa, 0);
	lv_obj_set_hidden(veil, false);
	// Under the rounded corners (they move themselves back on top), above
	// everything else.
	lv_obj_move_foreground(veil);
}

void dimmer_init(gui_config_t *cfg) {
	(void)cfg;
	level = config_get_int("screen", "extra_dim", 0);
	if (level < 0) {
		level = 0;
	}
	if (level > 100) {
		level = 100;
	}
	apply();
}

int dimmer_get(void) { return level; }

void dimmer_set(int value) {
	if (value < 0) {
		value = 0;
	}
	if (value > 100) {
		value = 100;
	}
	if (value == level) {
		return;
	}
	level = value;
	apply();
}

static int32_t track(long max) {
	int32_t t = (int32_t)(max / DIM_TRACK_DIVISOR);
	return t < DIM_TRACK_MIN ? DIM_TRACK_MIN : t;
}

void dimmer_slider_range(long max, int32_t *min_out, int32_t *max_out) {
	*min_out = 0;
	*max_out = track(max) + (int32_t)max - 1;
}

int32_t dimmer_slider_position(long max) {
	int32_t t = track(max);
	if (level > 0) {
		// level 100 -> 0, small levels -> just left of the backlight's minimum
		int32_t pos = t - (level * t + 99) / 100;
		return pos < 0 ? 0 : pos;
	}
	long hw = power_get_brightness();
	if (hw < 1) {
		hw = max;
	}
	return t + (int32_t)hw - 1;
}

static void split(int32_t pos, long max, long *hw, int *dim) {
	int32_t t = track(max);
	if (pos < t) {
		*hw = 1;
		*dim = (int)((t - pos) * 100 / t);
	} else {
		*hw = pos - t + 1;
		if (*hw > max) {
			*hw = max;
		}
		*dim = 0;
	}
}

void dimmer_slider_apply(int32_t pos, long max) {
	long hw;
	int dim;
	split(pos, max, &hw, &dim);
	power_set_brightness(hw);
	dimmer_set(dim);
}

void dimmer_slider_save(int32_t pos, long max) {
	long hw;
	int dim;
	split(pos, max, &hw, &dim);
	config_set_int("screen", "brightness", (int)hw);
	config_set_int("screen", "extra_dim", dim);
	config_save();
}

void dimmer_slider_label(int32_t pos, long max, char *buf, int len) {
	long hw;
	int dim;
	split(pos, max, &hw, &dim);
	if (dim > 0) {
		snprintf(buf, len, tr("brightness_extra_dim"), dim);
	} else {
		snprintf(buf, len, "%d%%", (int)((hw * 100 + max / 2) / max));
	}
}

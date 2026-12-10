#include "playerstylepage.h"

#include <stdint.h>

#include "src/gui/nowplaying/player.h"
#include "src/gui/shell/confirm.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"

lv_obj_t *playerstylepage_screen;

// Not a layout of its own: the cover screen lying over the player.
#define LAYOUT_COVER (-1)

// The upstream three first, in their own order, then the ones added since.
static const struct {
	const char *label;
	int layout;
} LAYOUTS[] = {
	{"musicsettings_layout_standard", PLAYER_LAYOUT_STANDARD},
	{"musicsettings_layout_alternative", PLAYER_LAYOUT_ALTERNATIVE},
	{"musicsettings_layout_studio", PLAYER_LAYOUT_STUDIO},
	{"Square", PLAYER_LAYOUT_COMPACT},
	{"Carousel", PLAYER_LAYOUT_CAROUSEL},
	{"musicsettings_layout_pod", PLAYER_LAYOUT_POD},
	// The cover over the whole screen, the player under it a swipe away.
	{"musicsettings_layout_cover", LAYOUT_COVER},
};
#define LAYOUT_COUNT ((int)(sizeof(LAYOUTS) / sizeof(LAYOUTS[0])))
static lv_obj_t *layout_pill[LAYOUT_COUNT];
static lv_obj_t *backdrop_pill[3];
static lv_obj_t *radius_pill[4];
static lv_obj_t *border_pill[3];
static lv_obj_t *dtap_pill[4];
static lv_obj_t *cover_accent_toggle;
static lv_obj_t *format_toggle;
static lv_obj_t *queue_pos_toggle;
static lv_obj_t *hide_back_toggle;

static const int RADIUS_VALUES[4] = {0, 8, 14, 24};

static void refresh_pills(void) {
	player_layout_t layout = player_layout_get();
	bool cover = player_cover_screen_get() != PLAYER_COVER_SCREEN_OFF;
	// While the skin's own player is on, none of these is what shows.
	bool skin = !cover && theme_skin_player();
	for (int i = 0; i < LAYOUT_COUNT; i++) {
		settingsrow_pill_active(layout_pill[i], !skin && (cover ? LAYOUTS[i].layout == LAYOUT_COVER
																: (int)layout == LAYOUTS[i].layout));
	}

	player_backdrop_mode_t bm = player_backdrop_mode_get();
	for (int i = 0; i < 3; i++) {
		settingsrow_pill_active(backdrop_pill[i], (int)bm == i);
	}

	int rad = player_art_radius_get();
	for (int i = 0; i < 4; i++) {
		settingsrow_pill_active(radius_pill[i], rad == RADIUS_VALUES[i]);
	}

	player_art_border_t ab = player_art_border_get();
	for (int i = 0; i < 3; i++) {
		settingsrow_pill_active(border_pill[i], (int)ab == i);
	}


	player_double_tap_action_t dt = player_double_tap_get();
	for (int i = 0; i < 4; i++) {
		settingsrow_pill_active(dtap_pill[i], (int)dt == i);
	}
}

static void layout_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int which = (int)(intptr_t)lv_event_get_user_data(e);
	// The last choice wins: a skin's own player (turntable, cassette, the
	// words) gives Now Playing up to the layout picked here.
	if (theme_nothing_player() != THEME_NOTHING_BASIC) {
		theme_set_nothing_player(THEME_NOTHING_BASIC);
	}
	if (theme_mosaic_player_wanted()) {
		theme_set_mosaic_player(false);
	}
	if (which == LAYOUT_COVER) {
		player_cover_screen_set(PLAYER_COVER_SCREEN_FILL);
	} else {
		player_cover_screen_set(PLAYER_COVER_SCREEN_OFF);
		player_layout_set((player_layout_t)which);
	}
	refresh_pills();
}


static void backdrop_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	player_backdrop_mode_set((player_backdrop_mode_t)(intptr_t)lv_event_get_user_data(e));
	refresh_pills();
}

static void radius_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (idx >= 0 && idx < 4) {
		player_art_radius_set(RADIUS_VALUES[idx]);
	}
	refresh_pills();
}

static void border_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	player_art_border_set((player_art_border_t)(intptr_t)lv_event_get_user_data(e));
	refresh_pills();
}

static void dtap_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	player_double_tap_set((player_double_tap_action_t)(intptr_t)lv_event_get_user_data(e));
	refresh_pills();
}

static void cover_accent_cb(lv_event_t *e) {
	(void)e;
	player_cover_accent_set(lv_obj_has_state(cover_accent_toggle, LV_STATE_CHECKED));
}

static void format_cb(lv_event_t *e) {
	(void)e;
	player_show_format_set(lv_obj_has_state(format_toggle, LV_STATE_CHECKED));
}

static void hide_back_cb(lv_event_t *e) {
	(void)e;
	back_btn_invisible_in_player_set(lv_obj_has_state(hide_back_toggle, LV_STATE_CHECKED));
}

static void queue_pos_cb(lv_event_t *e) {
	(void)e;
	player_show_queue_pos_set(lv_obj_has_state(queue_pos_toggle, LV_STATE_CHECKED));
}

// Every choice of this page as it is on a player that has never been set up,
// which for the ones the original Sonix has is what it starts with too.
void playerstylepage_reset_defaults(void) {
	player_layout_set(PLAYER_LAYOUT_STANDARD);
	player_cover_screen_set(PLAYER_COVER_SCREEN_OFF);
	player_backdrop_mode_set(PLAYER_BACKDROP_BLUR);
	player_art_radius_set(14);
	player_art_border_set(PLAYER_ART_BORDER_NONE);
	player_cover_accent_set(false);
	player_show_format_set(true);
	player_show_queue_pos_set(true);
	player_double_tap_set(PLAYER_DOUBLE_TAP_NEXT);
	back_btn_invisible_in_player_set(false);
	if (!cover_accent_toggle) {
		return;
	}
	lv_obj_remove_state(cover_accent_toggle, LV_STATE_CHECKED);
	lv_obj_add_state(format_toggle, LV_STATE_CHECKED);
	lv_obj_add_state(queue_pos_toggle, LV_STATE_CHECKED);
	lv_obj_remove_state(hide_back_toggle, LV_STATE_CHECKED);
	refresh_pills();
}

static void reset_action(void *user) {
	(void)user;
	playerstylepage_reset_defaults();
}

static void reset_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	confirm_show("playerstyle_reset_confirm", "playerstyle_reset_note", "reset", reset_action, NULL);
}

void playerstylepage_init(gui_config_t *cfg) {
	lv_obj_t *container = settingsrow_page(playerstylepage_screen, cfg, "Player style");

	lv_obj_t *layout_pills;
	settingsrow_pills(container, "musicsettings_player_layout", &layout_pills);
	for (int i = 0; i < LAYOUT_COUNT; i++) {
		layout_pill[i] = settingsrow_pill(layout_pills, LAYOUTS[i].label, LAYOUTS[i].layout, layout_cb);
	}


	lv_obj_t *backdrop_pills;
	settingsrow_pills(container, "Player backdrop", &backdrop_pills);
	backdrop_pill[0] = settingsrow_pill(backdrop_pills, "Blurred art", PLAYER_BACKDROP_BLUR, backdrop_cb);
	backdrop_pill[1] = settingsrow_pill(backdrop_pills, "Theme solid", PLAYER_BACKDROP_THEME, backdrop_cb);
	backdrop_pill[2] = settingsrow_pill(backdrop_pills, "Pitch black", PLAYER_BACKDROP_BLACK, backdrop_cb);

	lv_obj_t *radius_pills;
	settingsrow_pills(container, "Artwork corners", &radius_pills);
	radius_pill[0] = settingsrow_pill(radius_pills, "Sharp", 0, radius_cb);
	radius_pill[1] = settingsrow_pill(radius_pills, "8px", 1, radius_cb);
	radius_pill[2] = settingsrow_pill(radius_pills, "14px", 2, radius_cb);
	radius_pill[3] = settingsrow_pill(radius_pills, "24px", 3, radius_cb);

	lv_obj_t *border_pills;
	settingsrow_pills(container, "Artwork border", &border_pills);
	border_pill[0] = settingsrow_pill(border_pills, "Off", PLAYER_ART_BORDER_NONE, border_cb);
	border_pill[1] = settingsrow_pill(border_pills, "Theme", PLAYER_ART_BORDER_THEME, border_cb);
	border_pill[2] = settingsrow_pill(border_pills, "Accent", PLAYER_ART_BORDER_ACCENT, border_cb);

	settingsrow_toggle(container, "musicsettings_cover_accent", &cover_accent_toggle, cover_accent_cb);
	if (player_cover_accent()) {
		lv_obj_add_state(cover_accent_toggle, LV_STATE_CHECKED);
	}

	settingsrow_toggle(container, "Show format badge", &format_toggle, format_cb);
	if (player_show_format_get()) {
		lv_obj_add_state(format_toggle, LV_STATE_CHECKED);
	}

	settingsrow_toggle(container, "Show queue position", &queue_pos_toggle, queue_pos_cb);
	if (player_show_queue_pos_get()) {
		lv_obj_add_state(queue_pos_toggle, LV_STATE_CHECKED);
	}

	settingsrow_toggle(container, "playerstyle_hide_back", &hide_back_toggle, hide_back_cb);
	if (back_btn_invisible_in_player()) {
		lv_obj_add_state(hide_back_toggle, LV_STATE_CHECKED);
	}

	lv_obj_t *dtap_pills;
	settingsrow_pills(container, "Cover double-tap", &dtap_pills);
	dtap_pill[0] = settingsrow_pill(dtap_pills, "Next", PLAYER_DOUBLE_TAP_NEXT, dtap_cb);
	dtap_pill[1] = settingsrow_pill(dtap_pills, "Play/Pause", PLAYER_DOUBLE_TAP_PLAY_PAUSE, dtap_cb);
	dtap_pill[2] = settingsrow_pill(dtap_pills, "Fav", PLAYER_DOUBLE_TAP_FAVOURITE, dtap_cb);
	dtap_pill[3] = settingsrow_pill(dtap_pills, "Off", PLAYER_DOUBLE_TAP_OFF, dtap_cb);

	settingsrow_action(container, "sound_reset_defaults", reset_cb, NULL);

	refresh_pills();
	theme_register_refresh(refresh_pills);
}

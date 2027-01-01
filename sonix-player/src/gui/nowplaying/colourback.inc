// ---------------------------------------------------------------------------
// the page in the colours of the sleeve
//
// Included by player.c. Two choices of the Player backdrop: the colours standing
// still, and the same ones drifting. The picture (colourfield.h) lies under the
// whole page; the sleeve's panel and the controls block are made see-through
// over it. It holds the colours, not the sleeve, so it stays up while the next
// cover is being read and then melts into that one's colours.
//
// The drift redraws the page a few times a second, which is the one thing here
// that costs anything, so it runs only while somebody can be looking at it: the
// page on show, the screen on, music playing, no finger on the screen, and
// neither Energy Saver on nor animations off.
// ---------------------------------------------------------------------------

#define COLBACK_DRIFT_MS 160 // about six pictures a second
#define COLBACK_MELT_TICK_MS 60
#define COLBACK_MELT_MS 900

static lv_obj_t *colback_img;
static lv_timer_t *colback_timer;
static uint16_t *colback_px;
static lv_image_dsc_t colback_dsc;
static int colback_w, colback_h;
static colourfield_colours_t colback_now, colback_from, colback_to;
static bool colback_has;		 // colback_now holds something
static bool colback_up;			 // the page is showing it
static uint32_t colback_melt_at; // when the melt began, 0 for none
static uint32_t colback_last;
static float colback_seconds;

static bool colback_wanted(void) {
	return (backdrop_mode == PLAYER_BACKDROP_COLOURS || backdrop_mode == PLAYER_BACKDROP_DRIFT) && colback_img &&
		   !player_light_sleeve() && !glass_page_wanted();
}

static const lv_image_dsc_t *colback_picture(void) { return colback_wanted() && colback_px ? &colback_dsc : NULL; }

static bool colback_seen(void) {
	return colback_up && sheet_open && power_screen_is_on() && !tnp_on() && !ntp_page_on() && !cvs_up;
}

static bool colback_drifts(void) {
	return backdrop_mode == PLAYER_BACKDROP_DRIFT && motion_enabled() && !power_energy_saver() && progress_running;
}

// The rows that are not behind the full-width sleeve.
static int colback_first_row(void) {
	bool square = !layout_studio_now && !layout_compact_now && !layout_carousel_now && lyrics_progress == 0 &&
				  current_cover.pixels && !lv_anim_get(cover_img, NULL) && cover_base_scale == LV_SCALE_NONE &&
				  pause_progress == 0 && cover_box_w == colback_w;
	return square ? cover_box_h : 0;
}

static void colback_paint(int from) {
	colourfield_render(colback_px, colback_w, colback_h, from, colback_h, &colback_now, colback_seconds);
	lv_area_t area;
	lv_obj_get_coords(colback_img, &area);
	area.y1 += from;
	lv_obj_invalidate_area(colback_img, &area);
}

static void colback_tick(lv_timer_t *timer) {
	uint32_t now = lv_tick_get();
	uint32_t passed = now - colback_last;
	colback_last = now;
	if (!colback_seen() || (!colback_melt_at && !colback_drifts())) {
		return;
	}
	if (lv_indev_active() || quickpanel_is_open()) {
		return;
	}
	if (colback_drifts()) {
		// A tick that comes late does not make the patches jump.
		colback_seconds += (float)LV_MIN(passed, 2 * COLBACK_DRIFT_MS) / 1000.0f;
	}
	if (colback_melt_at) {
		float t = (float)(now - colback_melt_at) / COLBACK_MELT_MS;
		if (t >= 1) {
			t = 1;
			colback_melt_at = 0;
			lv_timer_set_period(timer, COLBACK_DRIFT_MS);
		}
		colourfield_mix(&colback_from, &colback_to, t * t * (3 - 2 * t), &colback_now);
		colback_paint(0);
		return;
	}
	colback_paint(colback_first_row());
}

// Takes the colours of what is on the page now.
static void colback_take(void) {
	if (!colback_wanted()) {
		return;
	}
	if (!colback_px) {
		colback_px = malloc((size_t)colback_w * (size_t)colback_h * sizeof(uint16_t));
		if (!colback_px) {
			return;
		}
		colback_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
		colback_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
		colback_dsc.header.w = (uint32_t)colback_w;
		colback_dsc.header.h = (uint32_t)colback_h;
		colback_dsc.header.stride = (uint32_t)colback_w * sizeof(uint16_t);
		colback_dsc.data = (const uint8_t *)colback_px;
		colback_dsc.data_size = (uint32_t)colback_w * (uint32_t)colback_h * sizeof(uint16_t);
		lv_image_set_src(colback_img, &colback_dsc);
	}
	colourfield_colours_t next;
	if (!current_cover.pixels || !colourfield_from_cover(&current_cover.dsc, &next)) {
		lv_color_t c = theme()->accent;
		colourfield_from_colour(((uint32_t)c.red << 16) | ((uint32_t)c.green << 8) | c.blue, &next);
	}
	if (colback_has && colback_seen() && motion_enabled()) {
		colback_from = colback_now;
		colback_to = next;
		colback_melt_at = lv_tick_get() | 1;
		lv_timer_set_period(colback_timer, COLBACK_MELT_TICK_MS);
		return;
	}
	colback_melt_at = 0;
	colback_now = next;
	colback_has = true;
	colback_paint(0);
}

// Puts the picture under the page, or takes it away again. Called after
// anything that may have given the panels their own fills back.
static void colback_sync(void) {
	if (!colback_img) {
		return;
	}
	if (colback_wanted()) {
		if (!colback_has || !colback_px) {
			colback_take();
		}
		if (!colback_px) {
			return;
		}
		colback_up = true;
		lv_obj_set_hidden(colback_img, false);
		lv_obj_move_background(colback_img);
		lv_obj_set_hidden(studio_bg, true);
		lv_obj_set_style_bg_opa(cover_panel, LV_OPA_TRANSP, 0);
		lv_obj_set_style_bg_opa(player_menu, LV_OPA_TRANSP, 0);
		lv_obj_set_style_bg_image_src(player_menu, NULL, 0);
		lv_timer_resume(colback_timer);
		return;
	}
	if (!colback_up) {
		return;
	}
	colback_up = false;
	colback_has = false;
	colback_melt_at = 0;
	lv_timer_pause(colback_timer);
	lv_obj_set_hidden(colback_img, true);
	lv_image_set_src(colback_img, NULL);
	free(colback_px);
	colback_px = NULL;
	apply_player_visual_style();
	apply_layout(); // last: Studio clears the panels again
}

static void colback_create(int w, int h) {
	colback_w = w;
	colback_h = h;
	colback_img = lv_image_create(player_screen);
	lv_obj_set_ignore_layout(colback_img, true);
	lv_obj_set_size(colback_img, w, h);
	lv_obj_set_pos(colback_img, 0, 0);
	lv_obj_set_clickable(colback_img, false);
	lv_obj_set_hidden(colback_img, true);
	lv_obj_move_background(colback_img);
	colback_timer = lv_timer_create(colback_tick, COLBACK_DRIFT_MS, NULL);
	lv_timer_pause(colback_timer);
}

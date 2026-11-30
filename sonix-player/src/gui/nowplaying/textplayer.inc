// The player in the text look. Part of player.c (included from it).
//
// Mosaic's text menu ([ui] text_menu, theme_text_menu()) has a player to match:
// the sleeve blurred across the whole screen, the artist and the record in
// large type across the top, a smaller sleeve on the left with the time under
// it, the title, what plays next in small type, and round outlined buttons
// along the bottom. The words of the song take the same page: the line being
// sung large, the one before it and the ones after it small.
//
// It is one more face of the same player, not another player: a page drawn
// over the usual one inside the sheet, told what to show from the places the
// usual one is told, and pressing the usual one's buttons. Laid out and
// written for this player; no artwork, font or code of anything else.
//
// Things here move by position and by the opacity of text, pictures and
// borders, never by an object's own opacity or a transform (see motion.h).

#define TNP_NEXT 3
#define TNP_LYR_ROWS 16
#define TNP_SLIDE_MS 350 // a new line of the words taking its place

typedef enum { TNP_TEXT, TNP_IMAGE, TNP_RING, TNP_BAR } tnp_kind_t;

// One thing of the page that arrives on its own when the player opens.
typedef struct {
	lv_obj_t *obj;
	tnp_kind_t kind;
	uint8_t base;	// its opacity at rest
	uint8_t shown;	// 0..255 of that
	int16_t from_ms; // when it starts to show, after the page opens
	int16_t land_ms; // when it is all there
} tnp_part_t;

enum {
	TP_BACK,
	TP_ARTIST,
	TP_ALBUM,
	TP_ART,
	TP_MIC,
	TP_MORE,
	TP_BAR,
	TP_LEFT,
	TP_ELAPSED,
	TP_TITLE,
	TP_NEXT0,
	TP_NEXT1,
	TP_NEXT2,
	TP_RING0,
	TP_RING1,
	TP_RING2,
	TP_CLOCK,
	TP_COUNT
};

enum { TG_BACK, TG_MIC, TG_MORE, TG_SHUFFLE, TG_REPEAT, TG_REPEAT1, TG_HEART, TG_HEART_ON, TG_PAUSE, TG_NOTE, TG_COUNT };

static const struct {
	const char *file, *instead;
	int px;
} TNP_GLYPHS[TG_COUNT] = {
	[TG_BACK] = {"arrow-left", "chevron-left", 48},
	[TG_MIC] = {"mic", "podcast-list", 24},
	[TG_MORE] = {"ellipsis-vertical", NULL, 24},
	[TG_SHUFFLE] = {"shuffle", NULL, 24},
	[TG_REPEAT] = {"repeat", NULL, 24},
	[TG_REPEAT1] = {"repeat-1", NULL, 24},
	[TG_HEART] = {"heart", "star", 24},
	[TG_HEART_ON] = {"heart-filled", "heart", 24},
	[TG_PAUSE] = {"pause", NULL, 72},
	[TG_NOTE] = {"music-note", NULL, 72},
};

static lv_obj_t *tnp_root;
static lv_obj_t *tnp_bg;
static lv_obj_t *tnp_art, *tnp_art_note, *tnp_pause;
static lv_obj_t *tnp_bar_fill, *tnp_seek;
static lv_obj_t *tnp_lyr, *tnp_lyr_col, *tnp_lyr_note;
static tnp_part_t tnp_parts[TP_COUNT];
static lv_image_dsc_t *tnp_glyphs[TG_COUNT];
static lv_font_t *tnp_f_artist, *tnp_f_album, *tnp_f_title;
static cover_image_t tnp_art_pic;
static bool tnp_have_bg;	// the blurred sleeve is up: the ink is white
static bool tnp_words;		// the words are on the page instead of the sleeve
static bool tnp_seeking;	// a finger is on the bar
static bool tnp_hid_chevron;
static bool tnp_leaving;
static int tnp_scale = 360; // the panel's width: every size below is for 360
static int tnp_bar_w;
static lv_timer_t *tnp_leave_timer;
// What is written under the title, and what it was worked out from.
static unsigned tnp_next_rev = ~0u;
static int tnp_next_at = -2;
static int tnp_next_mode = -1;
// The words: which line is the large one, and where each drawn line stands.
static int tnp_lyr_line = -3;
static unsigned tnp_lyr_gen = ~0u;
static int tnp_lyr_idx[TNP_LYR_ROWS], tnp_lyr_top[TNP_LYR_ROWS], tnp_lyr_n;

static int T(int v) { return v * tnp_scale / 360; }

static bool tnp_on(void) { return tnp_root != NULL; }

static bool tnp_words_showing(void) { return tnp_root && tnp_words; }

static lv_color_t tnp_ink(void) { return tnp_have_bg ? lv_color_white() : theme()->text_primary; }
static lv_color_t tnp_paper(void) { return tnp_have_bg ? lv_color_black() : theme()->screen_bg; }

// --- Parts -------------------------------------------------------------------

static bool tnp_ring_is_on(lv_obj_t *ring) { return lv_obj_get_user_data(ring) != NULL; }

static void tnp_part_alpha(tnp_part_t *p, int v) {
	if (!p->obj) {
		return;
	}
	p->shown = (uint8_t)LV_CLAMP(0, v, 255);
	lv_opa_t o = (lv_opa_t)((int)p->base * p->shown / 255);
	switch (p->kind) {
	case TNP_TEXT:
		lv_obj_set_style_text_opa(p->obj, o, 0);
		break;
	case TNP_IMAGE:
		// The sleeve: the picture, or the square that stands in for it.
		lv_obj_set_style_image_opa(tnp_art, o, 0);
		lv_obj_set_style_bg_opa(p->obj, (lv_opa_t)(o * 40 / 255), 0);
		lv_obj_set_style_image_opa(tnp_art_note, (lv_opa_t)(o * 150 / 255), 0);
		lv_obj_set_style_image_opa(tnp_pause, o, 0);
		break;
	case TNP_RING: {
		lv_obj_set_style_border_opa(p->obj, o, 0);
		lv_obj_set_style_bg_opa(p->obj, tnp_ring_is_on(p->obj) ? o : LV_OPA_TRANSP, 0);
		lv_obj_t *glyph = lv_obj_get_child(p->obj, 0);
		if (glyph) {
			lv_obj_set_style_image_opa(glyph, o, 0);
		}
		break;
	}
	case TNP_BAR:
		lv_obj_set_style_bg_opa(p->obj, (lv_opa_t)(o * 46 / 255), 0);
		lv_obj_set_style_bg_opa(tnp_bar_fill, o, 0);
		break;
	}
}

static void tnp_alpha_cb(void *var, int32_t v) { tnp_part_alpha(var, v); }
static void tnp_x_cb(void *var, int32_t v) { lv_obj_set_style_translate_x(((tnp_part_t *)var)->obj, v, 0); }
static void tnp_y_cb(void *var, int32_t v) { lv_obj_set_style_translate_y(((tnp_part_t *)var)->obj, v, 0); }

static void tnp_run(void *var, lv_anim_exec_xcb_t cb, int from, int to, int delay, int ms, lv_anim_path_cb_t path) {
	lv_anim_t a;
	lv_anim_init(&a);
	lv_anim_set_var(&a, var);
	lv_anim_set_exec_cb(&a, cb);
	lv_anim_set_values(&a, from, to);
	lv_anim_set_delay(&a, (uint32_t)LV_MAX(delay, 0));
	lv_anim_set_duration(&a, (uint32_t)LV_MAX(ms, 1));
	lv_anim_set_path_cb(&a, path);
	lv_anim_set_early_apply(&a, true);
	lv_anim_start(&a);
}

static void tnp_parts_still(void) {
	for (int i = 0; i < TP_COUNT; i++) {
		lv_anim_delete(&tnp_parts[i], NULL);
	}
}

// Which parts belong to the sleeve's view and which to the words'. The back
// ring, the clock and the three rings along the bottom are on both.
static bool tnp_part_of_sleeve(int i) { return i >= TP_ARTIST && i <= TP_NEXT2; }

static void tnp_parts_rest(void) {
	tnp_parts_still();
	for (int i = 0; i < TP_COUNT; i++) {
		tnp_part_t *p = &tnp_parts[i];
		if (!p->obj) {
			continue;
		}
		lv_obj_set_style_translate_x(p->obj, 0, 0);
		lv_obj_set_style_translate_y(p->obj, 0, 0);
		tnp_part_alpha(p, tnp_words && tnp_part_of_sleeve(i) ? 0 : 255);
	}
}

// --- The rings ---------------------------------------------------------------

static void tnp_ring_paint(lv_obj_t *ring) {
	bool on = tnp_ring_is_on(ring);
	lv_obj_set_style_border_color(ring, tnp_ink(), 0);
	lv_obj_set_style_bg_color(ring, tnp_ink(), 0);
	lv_obj_t *glyph = lv_obj_get_child(ring, 0);
	if (glyph) {
		lv_obj_set_style_image_recolor(glyph, on ? tnp_paper() : tnp_ink(), 0);
		lv_obj_set_style_image_recolor_opa(glyph, LV_OPA_COVER, 0);
	}
}

static void tnp_ring_set(int part, bool on, int glyph) {
	tnp_part_t *p = &tnp_parts[part];
	if (!p->obj) {
		return;
	}
	lv_obj_set_user_data(p->obj, on ? p->obj : NULL);
	lv_obj_t *img = lv_obj_get_child(p->obj, 0);
	if (img && glyph >= 0 && tnp_glyphs[glyph]) {
		lv_image_set_src(img, tnp_glyphs[glyph]);
	}
	tnp_ring_paint(p->obj);
	tnp_part_alpha(p, p->shown);
}

static lv_obj_t *tnp_ring_make(int part, int x, int y, int d, int stroke, int glyph, lv_event_cb_t cb) {
	lv_obj_t *ring = lv_obj_create(tnp_root);
	lv_obj_remove_style_all(ring);
	lv_obj_set_pos(ring, x, y);
	lv_obj_set_size(ring, d, d);
	lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_border_width(ring, stroke, 0);
	lv_obj_set_scrollable(ring, false);
	lv_obj_set_clickable(ring, true);
	lv_obj_set_ext_click_area(ring, T(8));
	lv_obj_t *img = lv_image_create(ring);
	lv_obj_set_clickable(img, false);
	if (tnp_glyphs[glyph]) {
		lv_image_set_src(img, tnp_glyphs[glyph]);
	}
	lv_obj_center(img);
	if (cb) {
		lv_obj_add_event_cb(ring, cb, LV_EVENT_CLICKED, NULL);
	}
	tnp_parts[part] = (tnp_part_t){.obj = ring, .kind = TNP_RING, .base = 255, .shown = 255};
	tnp_ring_paint(ring);
	return ring;
}

// --- What it says ------------------------------------------------------------

static lv_obj_t *tnp_label_make(int part, int x, int y, const lv_font_t *font, int base) {
	lv_obj_t *l = lv_label_create(tnp_root);
	lv_obj_set_pos(l, x, y);
	lv_obj_set_size(l, tnp_scale - x, lv_font_get_line_height(font));
	lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
	lv_obj_set_style_text_font(l, font, 0);
	lv_obj_set_clickable(l, false);
	lv_label_set_text(l, "");
	tnp_parts[part] = (tnp_part_t){.obj = l, .kind = TNP_TEXT, .base = (uint8_t)base, .shown = 255};
	return l;
}

// A line that may be longer than the screen: it stands, then travels (see
// scrolltext.h).
static lv_obj_t *tnp_line_make(int part, int x, int y, const lv_font_t *font, int base) {
	lv_obj_t *l = tnp_label_make(part, x, y, font, base);
	scrolltext_auto(l);
	return l;
}

// The same words again leave the line where it is: a text set anew starts its
// travel from the beginning, and the player says what it shows often.
static void tnp_say(int part, const char *text) {
	lv_obj_t *l = tnp_parts[part].obj;
	if (l && strcmp(lv_label_get_text(l), text) != 0) {
		lv_label_set_text(l, text);
	}
}

static void tnp_paint(void) {
	if (!tnp_root) {
		return;
	}
	lv_color_t ink = tnp_ink();
	lv_obj_set_style_bg_color(tnp_root, tnp_paper(), 0);
	for (int i = 0; i < TP_COUNT; i++) {
		tnp_part_t *p = &tnp_parts[i];
		if (!p->obj) {
			continue;
		}
		if (p->kind == TNP_TEXT) {
			lv_obj_set_style_text_color(p->obj, ink, 0);
		} else if (p->kind == TNP_RING) {
			tnp_ring_paint(p->obj);
		} else if (p->kind == TNP_BAR) {
			lv_obj_set_style_bg_color(p->obj, ink, 0);
			lv_obj_set_style_bg_color(tnp_bar_fill, ink, 0);
		} else {
			lv_obj_set_style_bg_color(p->obj, ink, 0);
			lv_obj_set_style_image_recolor(tnp_art_note, ink, 0);
			lv_obj_set_style_image_recolor_opa(tnp_art_note, LV_OPA_COVER, 0);
		}
	}
	lv_obj_set_style_text_color(tnp_lyr, ink, 0);
	lv_obj_set_style_text_color(tnp_lyr_note, ink, 0);
}

static void tnp_title_of(const char *path, char *out, size_t cap) {
	if (library_track_title(path, out, cap) && out[0]) {
		return;
	}
	const char *slash = strrchr(path, '/');
	snprintf(out, cap, "%.*s", (int)cap - 1, slash ? slash + 1 : path);
	char *dot = strrchr(out, '.');
	if (dot && dot != out) {
		*dot = 0;
	}
}

// What plays next, under the title: the queue's next three, in the order they
// will be played. Asked again only when the queue, the place in it or the mode
// has changed.
static void tnp_sync_next(void) {
	if (!tnp_root) {
		return;
	}
	unsigned rev = playlist_revision();
	int at = playlist_current_index();
	int mode = (int)playlist_get_mode();
	bool none = live_mode || audiobook_mode || podcast_mode || dlna_owns_playback();
	if (none) {
		at = -1;
	}
	if (rev == tnp_next_rev && at == tnp_next_at && mode == tnp_next_mode) {
		return;
	}
	tnp_next_rev = rev;
	tnp_next_at = at;
	tnp_next_mode = mode;
	int count = playlist_count();
	for (int i = 0; i < TNP_NEXT; i++) {
		char path[1024], title[256];
		title[0] = 0;
		if (at >= 0 && mode != PLAYBACK_MODE_REPEAT_ONE && at + 1 + i < count &&
			playlist_path_at(at + 1 + i, path, sizeof(path))) {
			tnp_title_of(path, title, sizeof(title));
		}
		tnp_say(TP_NEXT0 + i, title);
	}
}

static void tnp_sync_texts(void) {
	if (!tnp_root || !song_title_label || !song_artist_label) {
		return;
	}
	char up[512];
	device_state_t state;
	device_state_get(&state);
	gridpage_text_case(up, sizeof(up), lv_label_get_text(song_artist_label), true);
	tnp_say(TP_ARTIST, up);
	gridpage_text_case(up, sizeof(up), state.live ? "" : state.metadata.album, true);
	tnp_say(TP_ALBUM, up);
	tnp_say(TP_TITLE, lv_label_get_text(song_title_label));
	tnp_sync_next();
}

static void tnp_sync_buttons(void) {
	if (!tnp_root) {
		return;
	}
	playback_mode_t mode = playlist_get_mode();
	bool shuffle = mode == PLAYBACK_MODE_SHUFFLE || mode == PLAYBACK_MODE_SHUFFLE_REPEAT;
	bool repeat = mode == PLAYBACK_MODE_REPEAT_ALL || mode == PLAYBACK_MODE_REPEAT_ONE ||
				  mode == PLAYBACK_MODE_SHUFFLE_REPEAT;
	bool starred = fav_btn_icon && lv_image_get_src(fav_btn_icon) == &icon_star_filled;
	tnp_ring_set(TP_RING0, shuffle, TG_SHUFFLE);
	tnp_ring_set(TP_RING1, repeat, mode == PLAYBACK_MODE_REPEAT_ONE ? TG_REPEAT1 : TG_REPEAT);
	tnp_ring_set(TP_RING2, starred, starred ? TG_HEART_ON : TG_HEART);
	tnp_ring_set(TP_MIC, tnp_words, TG_MIC);
	tnp_sync_next(); // the mode decides what comes next
}

static void tnp_bar_set(int value) {
	if (!tnp_bar_fill) {
		return;
	}
	int w = (int)((int64_t)tnp_bar_w * LV_CLAMP(0, value, 1000) / 1000);
	if (w != lv_obj_get_width(tnp_bar_fill)) {
		lv_obj_set_width(tnp_bar_fill, w);
	}
}

// The clocks under the sleeve: how far in on the left, how much is left on the
// right.
static void tnp_time(double shown, double length) {
	if (!tnp_root || tnp_seeking) {
		return;
	}
	char text[40];
	formatDoubleSeconds(shown, text, sizeof(text));
	if (strcmp(lv_label_get_text(tnp_parts[TP_ELAPSED].obj), text) != 0) {
		lv_label_set_text(tnp_parts[TP_ELAPSED].obj, text);
	}
	if (length > 0) {
		double left = length - shown;
		text[0] = '-';
		formatDoubleSeconds(left < 0 ? 0 : left, text + 1, sizeof(text) - 1);
	} else {
		text[0] = 0;
	}
	if (strcmp(lv_label_get_text(tnp_parts[TP_LEFT].obj), text) != 0) {
		lv_label_set_text(tnp_parts[TP_LEFT].obj, text);
	}
	tnp_bar_set(length > 0 ? (int)(shown * 1000.0 / length) : 0);
	tnp_sync_next();
	if (tnp_parts[TP_CLOCK].obj && !lv_obj_is_hidden(tnp_parts[TP_CLOCK].obj)) {
		clocklabel_refresh(tnp_parts[TP_CLOCK].obj);
	}
}

static void tnp_smooth(double seconds) {
	if (!tnp_root || tnp_seeking || view_length <= 0.1) {
		return;
	}
	tnp_bar_set((int)((seconds - view_start) * 1000.0 / view_length));
}

static void tnp_status(audio_status_t status) {
	if (!tnp_root) {
		return;
	}
	bool paused = status == AUDIO_STATUS_PAUSED && !live_mode;
	if (paused == !lv_obj_is_hidden(tnp_pause)) {
		return;
	}
	lv_obj_set_hidden(tnp_pause, !paused);
	// The sleeve steps back behind the sign while the music waits.
	lv_obj_set_style_image_recolor(tnp_art, lv_color_black(), 0);
	lv_obj_set_style_image_recolor_opa(tnp_art, paused ? LV_OPA_50 : LV_OPA_TRANSP, 0);
}

// --- The sleeve --------------------------------------------------------------

static void tnp_cover_drop(void) {
	if (!tnp_root) {
		return;
	}
	lv_image_set_src(tnp_bg, NULL);
	lv_obj_set_hidden(tnp_bg, true);
	lv_image_set_src(tnp_art, NULL);
	lv_obj_set_hidden(tnp_art, true);
	lv_obj_set_hidden(tnp_art_note, false);
	cover_free(&tnp_art_pic);
	if (tnp_have_bg) {
		tnp_have_bg = false;
		tnp_paint();
	}
	tnp_part_alpha(&tnp_parts[TP_ART], tnp_parts[TP_ART].shown);
}

static void tnp_cover_sync(void) {
	if (!tnp_root) {
		return;
	}
	const lv_image_dsc_t *backdrop = lyrics_backdrop();
	bool have_bg = backdrop != NULL;
	if (have_bg) {
		if (lv_image_get_src(tnp_bg) != backdrop) {
			lv_image_set_src(tnp_bg, backdrop);
		}
		lv_obj_set_hidden(tnp_bg, false);
	} else {
		lv_image_set_src(tnp_bg, NULL);
		lv_obj_set_hidden(tnp_bg, true);
	}
	if (have_bg != tnp_have_bg) {
		tnp_have_bg = have_bg;
		tnp_paint();
	}
	if (current_cover.pixels && !tnp_art_pic.pixels) {
		int size = lv_obj_get_width(tnp_parts[TP_ART].obj);
		if (cover_scaled_copy(&current_cover, size, &tnp_art_pic)) {
			tnp_art_pic.dsc.data = tnp_art_pic.pixels;
			lv_image_set_src(tnp_art, &tnp_art_pic.dsc);
			lv_obj_center(tnp_art);
			lv_obj_set_hidden(tnp_art, false);
			lv_obj_set_hidden(tnp_art_note, true);
		}
	}
	tnp_part_alpha(&tnp_parts[TP_ART], tnp_parts[TP_ART].shown);
}

// --- The words ---------------------------------------------------------------

static void tnp_lyr_y_cb(void *var, int32_t v) { lv_obj_set_style_translate_y(var, v, 0); }

// The words as a whole, 0 to 255: each line keeps its own strength (the one
// being sung full, the others fainter) and all of them fade together.
static int tnp_lyr_alpha = 255;

static void tnp_lyr_opa_cb(void *var, int32_t v) {
	(void)var;
	tnp_lyr_alpha = (int)v;
	uint32_t n = lv_obj_get_child_count(tnp_lyr_col);
	for (uint32_t i = 0; i < n; i++) {
		lv_obj_t *row = lv_obj_get_child(tnp_lyr_col, (int32_t)i);
		int base = (int)(intptr_t)lv_obj_get_user_data(row);
		lv_obj_set_style_text_opa(row, (lv_opa_t)(base * tnp_lyr_alpha / 255), 0);
	}
	lv_obj_set_style_text_opa(tnp_lyr_note, (lv_opa_t)(153 * tnp_lyr_alpha / 255), 0);
}

static lv_obj_t *tnp_lyr_row(const char *text, const lv_font_t *font, int y, int max_rows, int opa, int *h_out) {
	int w = lv_obj_get_width(tnp_lyr);
	lv_point_t size;
	lv_text_get_size(&size, text, font, 0, 0, w, LV_TEXT_FLAG_NONE);
	int line = lv_font_get_line_height(font);
	int h = LV_CLAMP(line, size.y, line * max_rows);
	lv_obj_t *l = lv_label_create(tnp_lyr_col);
	lv_obj_set_pos(l, 0, y);
	lv_label_set_long_mode(l, max_rows > 1 ? LV_LABEL_LONG_WRAP : LV_LABEL_LONG_CLIP);
	lv_obj_set_size(l, w, h);
	lv_obj_set_style_text_font(l, font, 0);
	lv_obj_set_user_data(l, (void *)(intptr_t)opa);
	lv_obj_set_style_text_opa(l, (lv_opa_t)(opa * tnp_lyr_alpha / 255), 0);
	lv_obj_set_clickable(l, false);
	lv_label_set_text(l, text);
	*h_out = h;
	return l;
}

// The column for `line` being sung: the one before it small at the top, it
// large, then the ones after it small for as far as there is room. With
// `slide`, the column comes up from where the new line stood a moment ago.
static void tnp_lyr_draw(int line, bool slide) {
	int old_idx[TNP_LYR_ROWS], old_top[TNP_LYR_ROWS], old_n = tnp_lyr_n;
	memcpy(old_idx, tnp_lyr_idx, sizeof(old_idx));
	memcpy(old_top, tnp_lyr_top, sizeof(old_top));

	lv_anim_delete(tnp_lyr_col, tnp_lyr_y_cb);
	lv_obj_set_style_translate_y(tnp_lyr_col, 0, 0);
	lv_obj_clean(tnp_lyr_col);
	tnp_lyr_n = 0;
	tnp_lyr_line = line;
	tnp_lyr_gen = lyrics_generation;

	bool words = lyrics_loaded && lyrics_cur.count > 0;
	lv_obj_set_hidden(tnp_lyr_note, words);
	if (!words) {
		lv_label_set_text(tnp_lyr_note, lyrics_loaded ? tr("lyrics_none") : "");
		return;
	}

	const lv_font_t *big = &font_ui_32, *small = &font_ui_18;
	int room = lv_obj_get_height(tnp_lyr);
	int h = 0, y = 0;

	if (!lyrics_cur.synced) {
		// Untimed: the whole text, to be read at the finger's pace.
		for (int i = 0; i < lyrics_cur.count; i++) {
			const char *t = lyrics_cur.lines[i].text;
			tnp_lyr_row(t[0] ? t : " ", &font_ui_20, y, 12, 235, &h);
			y += h + T(2);
		}
		lv_obj_set_height(tnp_lyr_col, y + T(40));
		lv_obj_set_scrollable(tnp_lyr, true);
		lv_obj_set_scroll_dir(tnp_lyr, LV_DIR_VER);
		lv_obj_set_scrollbar_mode(tnp_lyr, LV_SCROLLBAR_MODE_OFF);
		return;
	}
	lv_obj_set_scrollable(tnp_lyr, false);
	lv_obj_set_height(tnp_lyr_col, room * 2);

	// The line before, in the room kept for it whether there is one or not,
	// so the large line never moves.
	int before = line - 1;
	while (before >= 0 && !lyrics_cur.lines[before].text[0]) {
		before--;
	}
	int small_h = lv_font_get_line_height(small);
	if (before >= 0) {
		tnp_lyr_row(lyrics_cur.lines[before].text, small, 0, 1, 115, &h);
	}
	y = small_h + T(4);

	const char *now = line >= 0 ? lyrics_cur.lines[line].text : lv_label_get_text(song_title_label);
	int now_top = y;
	tnp_lyr_row(now[0] ? now : "♪", big, y, 3, 255, &h);
	if (line >= 0) {
		tnp_lyr_idx[tnp_lyr_n] = line;
		tnp_lyr_top[tnp_lyr_n++] = y;
	}
	y += h + T(8);

	for (int i = line + 1; i < lyrics_cur.count && tnp_lyr_n < TNP_LYR_ROWS && y < room + small_h * 3; i++) {
		if (!lyrics_cur.lines[i].text[0]) {
			continue;
		}
		tnp_lyr_row(lyrics_cur.lines[i].text, small, y, 2, 170, &h);
		tnp_lyr_idx[tnp_lyr_n] = i;
		tnp_lyr_top[tnp_lyr_n++] = y;
		y += h + T(5);
	}

	if (!slide) {
		return;
	}
	for (int i = 0; i < old_n; i++) {
		if (old_idx[i] == line && old_top[i] != now_top) {
			tnp_run(tnp_lyr_col, tnp_lyr_y_cb, old_top[i] - now_top, 0, 0, TNP_SLIDE_MS, motion_path_decel);
			return;
		}
	}
}

static void tnp_lyrics_changed(void) {
	if (!tnp_root) {
		return;
	}
	tnp_lyr_line = -3;
	tnp_lyr_n = 0;
	if (tnp_words) {
		device_state_t state;
		device_state_get(&state);
		int line = lyrics_cur.synced
					   ? lyrics_line_at(&lyrics_cur, (int32_t)(state.progress_current_secs * 1000.0) + lyrics_offset_ms)
					   : -1;
		lv_obj_scroll_to_y(tnp_lyr, 0, LV_ANIM_OFF);
		tnp_lyr_draw(line, false);
	}
}

static void tnp_lyrics_follow(double seconds) {
	if (!tnp_root || !tnp_words) {
		return;
	}
	if (tnp_lyr_gen != lyrics_generation || tnp_lyr_line == -3) {
		tnp_lyrics_changed();
		return;
	}
	if (!lyrics_loaded || !lyrics_cur.synced || lyrics_cur.count == 0) {
		return;
	}
	int line = lyrics_line_at(&lyrics_cur, (int32_t)(seconds * 1000.0) + lyrics_offset_ms);
	// A pause between verses keeps the last words up.
	if (line >= 0 && !lyrics_cur.lines[line].text[0] && tnp_lyr_line >= 0 && tnp_lyr_line < line) {
		return;
	}
	if (line != tnp_lyr_line) {
		tnp_lyr_draw(line, motion_enabled());
	}
}

// The sleeve's view steps out and the words step in, or the other way round.
static void tnp_words_set(bool on, bool animate) {
	if (!tnp_root || on == tnp_words) {
		return;
	}
	tnp_words = on;
	lyrics_screen_hold_update();
	tnp_parts_still();
	lv_anim_delete(tnp_lyr, tnp_lyr_opa_cb);
	int ms = animate && motion_enabled() ? 190 : 0;
	for (int i = 0; i < TP_COUNT; i++) {
		tnp_part_t *p = &tnp_parts[i];
		if (!p->obj || !tnp_part_of_sleeve(i)) {
			continue;
		}
		lv_obj_set_style_translate_x(p->obj, 0, 0);
		if (ms) {
			tnp_run(p, tnp_alpha_cb, p->shown, on ? 0 : 255, 0, ms, lv_anim_path_linear);
		} else {
			tnp_part_alpha(p, on ? 0 : 255);
		}
		if (p->kind != TNP_TEXT) {
			lv_obj_set_clickable(p->obj, !on);
		}
	}
	lv_obj_set_clickable(tnp_seek, !on);
	lv_obj_set_hidden(tnp_lyr, !on);
	if (on) {
		if (ms) {
			tnp_lyr_alpha = 0;
		}
		tnp_lyrics_changed();
		lv_obj_move_foreground(tnp_lyr);
		if (ms) {
			tnp_run(tnp_lyr, tnp_lyr_opa_cb, 0, 255, ms, ms, lv_anim_path_linear);
		} else {
			tnp_lyr_opa_cb(tnp_lyr, 255);
		}
	}
	tnp_ring_set(TP_MIC, on, TG_MIC);
}

// --- Fingers -----------------------------------------------------------------

static void tnp_leave_now(lv_timer_t *t) {
	(void)t;
	tnp_leave_timer = NULL;
	tnp_leaving = false;
	player_sheet_close(false);
	gridpage_text_reveal(lv_screen_active());
}

// Out the way the reference leaves a page: everything gathers speed to the
// right and thins out, then the page under it is simply there.
static void tnp_leave(void) {
	if (!sheet_open || tnp_leaving) {
		return;
	}
	if (!motion_enabled()) {
		player_sheet_close(false);
		return;
	}
	tnp_leaving = true;
	tnp_parts_still();
	for (int i = 0; i < TP_COUNT; i++) {
		tnp_part_t *p = &tnp_parts[i];
		if (!p->obj || !p->shown) {
			continue;
		}
		tnp_run(p, tnp_x_cb, 0, T(64), 0, 162, motion_path_pow_in);
		tnp_run(p, tnp_alpha_cb, p->shown, 0, 40, 160, motion_path_quad_in);
	}
	if (tnp_words) {
		tnp_run(tnp_lyr, tnp_lyr_opa_cb, 255, 0, 0, 160, motion_path_quad_in);
	}
	tnp_leave_timer = lv_timer_create(tnp_leave_now, 217, NULL);
	lv_timer_set_repeat_count(tnp_leave_timer, 1);
}

// In, one thing after another: the artist first, then the record, the title
// and the small rings, the clocks, the rings along the bottom and what plays
// next, all of them coming to rest from the left together.
static void tnp_enter(void) {
	if (!tnp_root) {
		return;
	}
	tnp_parts_rest();
	if (!motion_enabled()) {
		return;
	}
	for (int i = 0; i < TP_COUNT; i++) {
		tnp_part_t *p = &tnp_parts[i];
		if (!p->obj || (tnp_words && tnp_part_of_sleeve(i))) {
			continue;
		}
		tnp_part_alpha(p, 0);
		tnp_run(p, tnp_alpha_cb, 0, 255, p->from_ms, p->land_ms - p->from_ms, motion_path_quad_out);
		if (i == TP_BACK) {
			// The ring swings in from below its corner.
			tnp_run(p, tnp_x_cb, T(-22), 0, 0, 400, motion_path_cubic_out);
			tnp_run(p, tnp_y_cb, T(32), 0, 0, 367, motion_path_cubic_out);
		} else if (i != TP_CLOCK) {
			tnp_run(p, tnp_x_cb, T(-60), 0, 0, 340, motion_path_exp_out);
		}
	}
	if (tnp_words) {
		tnp_run(tnp_lyr, tnp_lyr_opa_cb, 0, 255, 50, 280, motion_path_quad_out);
	}
}

static void tnp_back_cb(lv_event_t *e) {
	(void)e;
	if (!player_sheet_drag_active()) {
		tnp_leave();
	}
}

static void tnp_mic_cb(lv_event_t *e) {
	(void)e;
	if (player_sheet_drag_active()) {
		return;
	}
	if (tnp_words) {
		tnp_words_set(false, true);
		return;
	}
	if (lyrics_loaded && lyrics_cur.count > 0) {
		tnp_words_set(true, true);
	} else if (lyrics_available()) {
		lyrics_offer_download(); // none with the file: ask whether to look for some
	} else {
		toast_plain(tr("lyrics_none"));
	}
}

static void tnp_words_tap_cb(lv_event_t *e) {
	(void)e;
	lv_indev_t *indev = lv_indev_active();
	if (player_sheet_drag_active() || (indev && lv_indev_get_scroll_obj(indev))) {
		return;
	}
	tnp_words_set(false, true);
}

static void tnp_art_cb(lv_event_t *e) {
	if (!player_sheet_drag_active()) {
		play_btn_event_cb(e);
	}
}

static void tnp_next_cb(lv_event_t *e) {
	(void)e;
	if (!player_sheet_drag_active()) {
		player_screen_next();
	}
}

static void tnp_fav_cb(lv_event_t *e) {
	(void)e;
	if (!player_sheet_drag_active() && fav_btn_obj) {
		lv_obj_send_event(fav_btn_obj, LV_EVENT_CLICKED, NULL);
	}
}

static void tnp_more_cb(lv_event_t *e) {
	if (!player_sheet_drag_active()) {
		more_btn_event_cb(e);
	}
}

// Shuffle and repeat are two rings here and one six-way switch in the player:
// each ring moves between the modes that differ only in its own half.
static void tnp_shuffle_cb(lv_event_t *e) {
	(void)e;
	if (player_sheet_drag_active()) {
		return;
	}
	playback_mode_t next;
	switch (playlist_get_mode()) {
	case PLAYBACK_MODE_SHUFFLE:
		next = PLAYBACK_MODE_NORMAL;
		break;
	case PLAYBACK_MODE_SHUFFLE_REPEAT:
		next = PLAYBACK_MODE_REPEAT_ALL;
		break;
	case PLAYBACK_MODE_REPEAT_ALL:
		next = PLAYBACK_MODE_SHUFFLE_REPEAT;
		break;
	default:
		next = PLAYBACK_MODE_SHUFFLE;
		break;
	}
	playlist_set_mode(next);
	update_repeat_button();
}

static void tnp_repeat_cb(lv_event_t *e) {
	(void)e;
	if (player_sheet_drag_active()) {
		return;
	}
	playback_mode_t next;
	switch (playlist_get_mode()) {
	case PLAYBACK_MODE_NORMAL:
	case PLAYBACK_MODE_STOP_AFTER:
		next = PLAYBACK_MODE_REPEAT_ALL;
		break;
	case PLAYBACK_MODE_REPEAT_ALL:
		next = PLAYBACK_MODE_REPEAT_ONE;
		break;
	case PLAYBACK_MODE_SHUFFLE:
		next = PLAYBACK_MODE_SHUFFLE_REPEAT;
		break;
	case PLAYBACK_MODE_SHUFFLE_REPEAT:
		next = PLAYBACK_MODE_SHUFFLE;
		break;
	default:
		next = PLAYBACK_MODE_NORMAL;
		break;
	}
	playlist_set_mode(next);
	update_repeat_button();
}

// The bar under the sleeve is a hair's width: the finger gets a strip around
// it, and the left clock says where it would land.
static void tnp_seek_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	lv_indev_t *indev = lv_indev_active();
	if (!indev || view_length <= 0.1 || live_mode) {
		return;
	}
	lv_point_t p;
	lv_indev_get_point(indev, &p);
	lv_area_t box;
	lv_obj_get_coords(tnp_parts[TP_BAR].obj, &box);
	int value = (int)((int64_t)(p.x - box.x1) * 1000 / LV_MAX(tnp_bar_w, 1));
	value = LV_CLAMP(0, value, 1000);
	if (code == LV_EVENT_PRESSED || code == LV_EVENT_PRESSING) {
		tnp_seeking = true;
		tnp_bar_set(value);
		char text[40];
		formatDoubleSeconds(view_length * value / 1000.0, text, sizeof(text));
		lv_label_set_text(tnp_parts[TP_ELAPSED].obj, text);
	} else if (code == LV_EVENT_RELEASED) {
		tnp_seeking = false;
		device_state_seek(view_seconds(value));
	} else if (code == LV_EVENT_PRESS_LOST) {
		tnp_seeking = false;
	}
}

// --- Building and taking down ------------------------------------------------

static void tnp_chevron(bool hide) {
	if (hide != tnp_hid_chevron) {
		tnp_hid_chevron = hide;
		back_btn_force_hidden(hide);
	}
}

// The sheet has been put away, by whatever route.
static void tnp_closed(void) {
	if (tnp_leave_timer) {
		lv_timer_delete(tnp_leave_timer);
		tnp_leave_timer = NULL;
	}
	tnp_leaving = false;
	tnp_seeking = false;
	tnp_chevron(false);
	if (tnp_root) {
		tnp_parts_rest();
		lv_anim_delete(tnp_lyr, tnp_lyr_opa_cb);
		tnp_lyr_opa_cb(tnp_lyr, 255);
	}
}

static void tnp_destroy(void) {
	if (!tnp_root) {
		return;
	}
	if (tnp_leave_timer) {
		lv_timer_delete(tnp_leave_timer);
		tnp_leave_timer = NULL;
	}
	tnp_leaving = false;
	tnp_parts_still();
	lv_anim_delete(tnp_lyr_col, NULL);
	lv_anim_delete(tnp_lyr, NULL);
	lv_obj_delete(tnp_root);
	tnp_root = NULL;
	memset(tnp_parts, 0, sizeof(tnp_parts));
	for (int i = 0; i < TG_COUNT; i++) {
		iconpack_preview_free(tnp_glyphs[i]);
		tnp_glyphs[i] = NULL;
	}
	cover_free(&tnp_art_pic);
	fonts_preview_close(tnp_f_artist);
	fonts_preview_close(tnp_f_album);
	fonts_preview_close(tnp_f_title);
	tnp_f_artist = tnp_f_album = tnp_f_title = NULL;
	tnp_words = false;
	tnp_have_bg = false;
	tnp_seeking = false;
	tnp_lyr_alpha = 255;
	tnp_next_rev = ~0u;
	tnp_lyr_n = 0;
	tnp_chevron(false);
	lv_obj_set_hidden(cover_panel, false);
	lv_obj_set_hidden(player_menu, false);
	lyrics_screen_hold_update();
}

static void tnp_strip(lv_obj_t *obj) {
	lv_obj_add_event_cb(obj, panel_edge_drag_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(obj, panel_edge_drag_cb, LV_EVENT_PRESSING, NULL);
	lv_obj_add_event_cb(obj, panel_edge_drag_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(obj, panel_edge_drag_cb, LV_EVENT_PRESS_LOST, NULL);
}

static void tnp_build(void) {
	int sw = (int)lv_obj_get_width(player_screen), sh = (int)lv_obj_get_height(player_screen);
	tnp_scale = sw;
	const char *pack = iconpack_current();
	for (int i = 0; i < TG_COUNT; i++) {
		tnp_glyphs[i] = iconpack_preview(pack, TNP_GLYPHS[i].file, false, T(TNP_GLYPHS[i].px));
		if (!tnp_glyphs[i] && TNP_GLYPHS[i].instead) {
			tnp_glyphs[i] = iconpack_preview(pack, TNP_GLYPHS[i].instead, false, T(TNP_GLYPHS[i].px));
		}
		if (!tnp_glyphs[i]) {
			tnp_glyphs[i] = iconpack_preview("", TNP_GLYPHS[i].instead ? TNP_GLYPHS[i].instead : TNP_GLYPHS[i].file,
											 false, T(TNP_GLYPHS[i].px));
		}
	}
	const char *face = fonts_get_custom();
	tnp_f_artist = fonts_preview_open_bold(face, T(34));
	tnp_f_album = fonts_preview_open(face, T(34));
	tnp_f_title = fonts_preview_open(face, T(40));
	const lv_font_t *f_artist = tnp_f_artist ? tnp_f_artist : &font_ui_32;
	const lv_font_t *f_album = tnp_f_album ? tnp_f_album : &font_ui_32;
	const lv_font_t *f_title = tnp_f_title ? tnp_f_title : &font_ui_32;

	tnp_root = lv_obj_create(player_screen);
	lv_obj_remove_style_all(tnp_root);
	lv_obj_set_pos(tnp_root, 0, 0);
	lv_obj_set_size(tnp_root, sw, sh);
	lv_obj_set_style_bg_opa(tnp_root, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(tnp_root, false);
	player_sheet_attach_drag(tnp_root, false);

	tnp_bg = lv_image_create(tnp_root);
	lv_obj_set_pos(tnp_bg, 0, 0);
	lv_obj_set_clickable(tnp_bg, false);
	lv_obj_set_hidden(tnp_bg, true);

	// The pull that opens the control centre, where the status bar would be.
	lv_obj_t *edge = lv_obj_create(tnp_root);
	lv_obj_remove_style_all(edge);
	lv_obj_set_pos(edge, 0, 0);
	lv_obj_set_size(edge, sw, bar_height > 0 ? bar_height : T(40));
	lv_obj_set_scrollable(edge, false);
	lv_obj_set_clickable(edge, true);
	tnp_strip(edge);

	int x = T(21), art = T(216), art_y = T(204);
	lv_obj_t *l = tnp_line_make(TP_ARTIST, x, T(124), f_artist, 255);
	l = tnp_line_make(TP_ALBUM, x, T(160), f_album, 217);
	(void)l;

	lv_obj_t *box = lv_obj_create(tnp_root);
	lv_obj_remove_style_all(box);
	lv_obj_set_pos(box, x, art_y);
	lv_obj_set_size(box, art, art);
	lv_obj_set_scrollable(box, false);
	lv_obj_set_clickable(box, true);
	lv_obj_add_event_cb(box, tnp_art_cb, LV_EVENT_CLICKED, NULL);
	player_sheet_attach_drag(box, false);
	tnp_art = lv_image_create(box);
	lv_obj_set_clickable(tnp_art, false);
	lv_obj_set_hidden(tnp_art, true);
	tnp_art_note = lv_image_create(box);
	lv_obj_set_clickable(tnp_art_note, false);
	if (tnp_glyphs[TG_NOTE]) {
		lv_image_set_src(tnp_art_note, tnp_glyphs[TG_NOTE]);
	}
	lv_obj_center(tnp_art_note);
	tnp_pause = lv_image_create(box);
	lv_obj_set_clickable(tnp_pause, false);
	if (tnp_glyphs[TG_PAUSE]) {
		lv_image_set_src(tnp_pause, tnp_glyphs[TG_PAUSE]);
	}
	lv_obj_center(tnp_pause);
	lv_obj_set_hidden(tnp_pause, true);
	tnp_parts[TP_ART] = (tnp_part_t){.obj = box, .kind = TNP_IMAGE, .base = 255, .shown = 255};

	int ring = T(46), col = x + art + T(14);
	tnp_ring_make(TP_MIC, col, art_y + art - ring, ring, T(4), TG_MIC, tnp_mic_cb);
	tnp_ring_make(TP_MORE, col, art_y + art - 2 * ring - T(12), ring, T(4), TG_MORE, tnp_more_cb);

	int bar_y = art_y + art + T(5);
	tnp_bar_w = art;
	lv_obj_t *bar = lv_obj_create(tnp_root);
	lv_obj_remove_style_all(bar);
	lv_obj_set_pos(bar, x, bar_y);
	lv_obj_set_size(bar, art, T(3));
	lv_obj_set_scrollable(bar, false);
	lv_obj_set_clickable(bar, false);
	tnp_bar_fill = lv_obj_create(bar);
	lv_obj_remove_style_all(tnp_bar_fill);
	lv_obj_set_pos(tnp_bar_fill, 0, 0);
	lv_obj_set_size(tnp_bar_fill, 0, T(3));
	lv_obj_set_clickable(tnp_bar_fill, false);
	tnp_parts[TP_BAR] = (tnp_part_t){.obj = bar, .kind = TNP_BAR, .base = 255, .shown = 255};

	tnp_seek = lv_obj_create(tnp_root);
	lv_obj_remove_style_all(tnp_seek);
	lv_obj_set_pos(tnp_seek, x, bar_y - T(16));
	lv_obj_set_size(tnp_seek, art, T(34));
	lv_obj_set_scrollable(tnp_seek, false);
	lv_obj_set_clickable(tnp_seek, true);
	lv_obj_add_event_cb(tnp_seek, tnp_seek_cb, LV_EVENT_ALL, NULL);

	int time_y = bar_y + T(5);
	l = tnp_label_make(TP_ELAPSED, x, time_y, &font_ui_18, 230);
	lv_obj_set_width(l, art / 2);
	l = tnp_label_make(TP_LEFT, x + art / 2, time_y, &font_ui_18, 230);
	lv_obj_set_width(l, art - art / 2);
	lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_RIGHT, 0);

	int title_y = time_y + lv_font_get_line_height(&font_ui_18) - T(2);
	tnp_line_make(TP_TITLE, x, title_y, f_title, 255);
	int next_y = title_y + lv_font_get_line_height(f_title) + T(1);
	int pitch = lv_font_get_line_height(&font_ui_16) - T(1);
	for (int i = 0; i < TNP_NEXT; i++) {
		l = tnp_line_make(TP_NEXT0 + i, T(75), next_y + i * pitch, &font_ui_16, 153);
		lv_obj_set_clickable(l, true);
		lv_obj_set_ext_click_area(l, T(4));
		lv_obj_add_event_cb(l, tnp_next_cb, LV_EVENT_CLICKED, NULL);
	}

	int ring_y = sh - T(60);
	static const lv_event_cb_t RING_CB[3] = {tnp_shuffle_cb, tnp_repeat_cb, tnp_fav_cb};
	static const int RING_GLYPH[3] = {TG_SHUFFLE, TG_REPEAT, TG_HEART};
	for (int i = 0; i < 3; i++) {
		int cx = T(48) + i * (sw - 2 * T(48)) / 2;
		tnp_ring_make(TP_RING0 + i, cx - ring / 2, ring_y, ring, T(4), RING_GLYPH[i], RING_CB[i]);
	}

	// The way back: a large ring the corner of the screen cuts into.
	lv_obj_t *back = tnp_ring_make(TP_BACK, T(-3), T(-20), T(97), T(6), TG_BACK, tnp_back_cb);
	lv_obj_set_ext_click_area(back, 0);
	tnp_strip(back);

	lv_obj_t *clock = clocklabel_create(tnp_root, &font_ui_18, 18, &font_ui_14, 14);
	lv_obj_set_clickable(clock, false);
	lv_obj_align(clock, LV_ALIGN_TOP_RIGHT, -T(21), T(12));
	tnp_parts[TP_CLOCK] = (tnp_part_t){.obj = clock, .kind = TNP_TEXT, .base = 217, .shown = 255};
	clocklabel_refresh(clock);

	// The words: a window from under the back ring to above the rings.
	int lyr_y = T(112);
	tnp_lyr = lv_obj_create(tnp_root);
	lv_obj_remove_style_all(tnp_lyr);
	lv_obj_set_pos(tnp_lyr, x, lyr_y);
	lv_obj_set_size(tnp_lyr, sw - 2 * x, ring_y - T(14) - lyr_y);
	lv_obj_set_scrollable(tnp_lyr, false);
	lv_obj_set_clickable(tnp_lyr, true);
	lv_obj_add_event_cb(tnp_lyr, tnp_words_tap_cb, LV_EVENT_CLICKED, NULL);
	player_sheet_attach_drag(tnp_lyr, false);
	lv_obj_set_hidden(tnp_lyr, true);
	tnp_lyr_col = lv_obj_create(tnp_lyr);
	lv_obj_remove_style_all(tnp_lyr_col);
	lv_obj_set_pos(tnp_lyr_col, 0, 0);
	lv_obj_set_size(tnp_lyr_col, sw - 2 * x, sh);
	lv_obj_set_scrollable(tnp_lyr_col, false);
	lv_obj_set_clickable(tnp_lyr_col, false);
	tnp_lyr_note = lv_label_create(tnp_lyr);
	lv_obj_set_style_text_font(tnp_lyr_note, &font_ui_24, 0);
	lv_obj_set_clickable(tnp_lyr_note, false);
	lv_obj_set_pos(tnp_lyr_note, 0, T(24));
	lv_label_set_text(tnp_lyr_note, "");
	tnp_lyr_opa_cb(tnp_lyr, 255);

	// When each thing arrives after the page opens (see tnp_enter).
	static const int16_t WHEN[TP_COUNT][2] = {
		[TP_BACK] = {0, 333},	  [TP_ARTIST] = {17, 334}, [TP_ALBUM] = {33, 267},	[TP_ART] = {0, 333},
		[TP_MIC] = {50, 334},	  [TP_MORE] = {50, 334},   [TP_BAR] = {67, 317},	[TP_LEFT] = {67, 317},
		[TP_ELAPSED] = {100, 317}, [TP_TITLE] = {50, 317},  [TP_NEXT0] = {150, 317}, [TP_NEXT1] = {167, 334},
		[TP_NEXT2] = {184, 350},  [TP_RING0] = {133, 300}, [TP_RING1] = {133, 300}, [TP_RING2] = {133, 300},
		[TP_CLOCK] = {317, 334},
	};
	for (int i = 0; i < TP_COUNT; i++) {
		tnp_parts[i].from_ms = WHEN[i][0];
		tnp_parts[i].land_ms = WHEN[i][1];
	}

	// The usual player waits under this one without being drawn or animated.
	lv_obj_set_hidden(cover_panel, true);
	lv_obj_set_hidden(player_menu, true);
	lv_obj_move_foreground(tnp_root);
}

static void tnp_fonts_changed(void) {
	if (tnp_root) {
		bool words = tnp_words;
		tnp_destroy();
		tnp_ensure();
		tnp_words_set(words, false);
	}
}

// Puts the page up or takes it down as the look is switched, and brings what
// it shows in step with the player under it.
static void tnp_ensure(void) {
	static bool hooked;
	if (!player_menu || !cover_panel) {
		return;
	}
	bool want = theme_text_menu();
	if (!want) {
		tnp_destroy();
		return;
	}
	if (!hooked) {
		hooked = true;
		fonts_register_change(tnp_fonts_changed);
	}
	if (!tnp_root) {
		tnp_build();
	}
	lv_obj_set_hidden(tnp_parts[TP_CLOCK].obj, bar_always);
	tnp_cover_sync();
	tnp_paint();
	tnp_sync_texts();
	tnp_sync_buttons();
	tnp_parts_rest();
	device_state_t state;
	device_state_get(&state);
	tnp_status(state.status);
	tnp_time(state.progress_current_secs - view_start, view_length);
	tnp_chevron(sheet_open);
}

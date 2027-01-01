#include "src/gui/nowplaying/colourfield.h"

#include <math.h>
#include <string.h>

// ---------------------------------------------------------------------------
// The colours
//
// The sleeve is sampled on a grid and its pixels sorted by hue. The fullest
// hues win, a vivid pixel counting for more than a dull one, so a sleeve that
// is mostly black with one red figure on it gives red and not grey.
// ---------------------------------------------------------------------------

#define SAMPLES 40		  // across and down
#define HUES 12			  // 30 degrees each
#define GREYS 2			  // a dark and a light one
#define MIN_SHARE 0.05f	  // of the strongest hue, below which a hue is a speck
#define NEXT_DOOR 0.3f	  // what the neighbours of a chosen hue still count for
#define VIVID_SHARE 0.06f // of the sleeve, below which it is a grey sleeve

#define PEAK_MIN 78.0f	 // brightest channel of a patch, so a black sleeve still glows
#define PEAK_MAX 176.0f	 // and no brighter than this
#define LUMA_MAX 104.0f	 // what white writing still reads on
#define KEEP_SAT 1.35f	 // the average of many pixels is duller than any of them
#define CHROMA_MIN 0.40f // of the peak: a faded sleeve still gives a colour and not a grey
#define CHROMA_MAX 0.82f // of the peak: a little softer than pure

typedef struct {
	float r, g, b, x, y, weight;
} bin_t;

static float max3(float a, float b, float c) { return fmaxf(a, fmaxf(b, c)); }
static float min3(float a, float b, float c) { return fminf(a, fminf(b, c)); }

static void tone(float c[3]) {
	float hi = max3(c[0], c[1], c[2]), lo = min3(c[0], c[1], c[2]);
	if (hi < 1.0f) {
		c[0] = c[1] = c[2] = PEAK_MIN * 0.5f;
		return;
	}
	float chroma = (hi - lo) / hi;
	if (chroma > 0.08f) {
		float want = fminf(fmaxf(chroma * KEEP_SAT, CHROMA_MIN), CHROMA_MAX);
		for (int i = 0; i < 3; i++) {
			c[i] = hi - (hi - c[i]) * want / chroma;
		}
	}
	float peak = hi < PEAK_MIN ? PEAK_MIN : (hi > PEAK_MAX ? PEAK_MAX : hi);
	float luma = (0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2]) * peak / hi;
	if (luma > LUMA_MAX) {
		peak *= LUMA_MAX / luma;
	}
	for (int i = 0; i < 3; i++) {
		c[i] *= peak / hi;
	}
}

static void scale(const float in[3], float k, float out[3]) {
	for (int i = 0; i < 3; i++) {
		out[i] = fminf(in[i] * k, 255.0f);
	}
}

// Fills the patches past the first `n` with darker and lighter takes on the
// ones there are, so a sleeve of a single colour still has some depth.
static void fill_up(colourfield_colours_t *f, int n) {
	static const float K[COLOURFIELD_PATCHES] = {1.0f, 0.55f, 0.72f, 0.4f};
	for (int i = n; i < COLOURFIELD_PATCHES; i++) {
		scale(f->c[i % n], K[i], f->c[i]);
	}
}

void colourfield_from_colour(uint32_t rgb, colourfield_colours_t *out) {
	out->c[0][0] = (float)((rgb >> 16) & 0xFF);
	out->c[0][1] = (float)((rgb >> 8) & 0xFF);
	out->c[0][2] = (float)(rgb & 0xFF);
	tone(out->c[0]);
	fill_up(out, 1);
}

// Where each patch lives, as a part of the page.
static const float HOME[COLOURFIELD_PATCHES][2] = {{0.12f, 0.14f}, {0.90f, 0.22f}, {0.14f, 0.74f}, {0.88f, 0.88f}};

// Hands every colour the free corner nearest to where it was on the sleeve.
static void settle_in_corners(colourfield_colours_t *f, const float at[COLOURFIELD_PATCHES][2]) {
	colourfield_colours_t in = *f;
	bool taken[COLOURFIELD_PATCHES] = {false};
	for (int i = 0; i < COLOURFIELD_PATCHES; i++) {
		int best = -1;
		float best_d = 0;
		for (int j = 0; j < COLOURFIELD_PATCHES; j++) {
			float dx = at[i][0] - HOME[j][0], dy = at[i][1] - HOME[j][1];
			float d = dx * dx + dy * dy;
			if (!taken[j] && (best < 0 || d < best_d)) {
				best = j;
				best_d = d;
			}
		}
		taken[best] = true;
		memcpy(f->c[best], in.c[i], sizeof(f->c[best]));
	}
}

bool colourfield_from_cover(const lv_image_dsc_t *cover, colourfield_colours_t *out) {
	if (!cover || !cover->data || cover->header.cf != LV_COLOR_FORMAT_RGB565 || !cover->header.w || !cover->header.h) {
		return false;
	}
	bin_t bins[HUES + GREYS];
	memset(bins, 0, sizeof(bins));
	float vivid = 0;
	for (int sy = 0; sy < SAMPLES; sy++) {
		const uint16_t *row =
			(const uint16_t *)(cover->data + (size_t)((2 * sy + 1) * (int)cover->header.h / (2 * SAMPLES)) * cover->header.stride);
		for (int sx = 0; sx < SAMPLES; sx++) {
			uint16_t px = row[(2 * sx + 1) * (int)cover->header.w / (2 * SAMPLES)];
			float r = (float)((px >> 11) & 31) * (255.0f / 31), g = (float)((px >> 5) & 63) * (255.0f / 63),
				  b = (float)(px & 31) * (255.0f / 31);
			float hi = max3(r, g, b), d = hi - min3(r, g, b);
			int i;
			float weight;
			if (d < 26 || d < hi * 0.16f) {
				i = HUES + (hi > 120);
				weight = 0.12f + hi / 1600;
			} else {
				float hue = hi == r ? (g - b) / d : (hi == g ? 2 + (b - r) / d : 4 + (r - g) / d); // 0..6
				i = ((int)floorf(hue * HUES / 6 + 0.5f) + HUES) % HUES;
				weight = (d / hi) * (0.25f + hi / 255);
				vivid += weight;
				weight *= d / hi; // a small bright sun counts beside a large dull sky
			}
			bin_t *p = &bins[i];
			p->r += r * weight;
			p->g += g * weight;
			p->b += b * weight;
			p->x += (float)sx * weight;
			p->y += (float)sy * weight;
			p->weight += weight;
		}
	}
	int from = 0, to = HUES + GREYS;
	if (vivid < VIVID_SHARE * SAMPLES * SAMPLES) {
		from = vivid < 0.01f * SAMPLES * SAMPLES ? HUES : 0;
	} else {
		to = HUES; // there is colour: grey would only muddy it
	}

	float at[COLOURFIELD_PATCHES][2];
	float top = 0;
	int n = 0;
	while (n < COLOURFIELD_PATCHES) {
		int best = -1;
		for (int i = from; i < to; i++) {
			if (bins[i].weight > 0 && (best < 0 || bins[i].weight > bins[best].weight)) {
				best = i;
			}
		}
		if (best < 0 || (n && bins[best].weight < top * MIN_SHARE)) {
			break;
		}
		bin_t *p = &bins[best];
		if (!n) {
			top = p->weight;
		}
		out->c[n][0] = p->r / p->weight;
		out->c[n][1] = p->g / p->weight;
		out->c[n][2] = p->b / p->weight;
		tone(out->c[n]);
		at[n][0] = p->x / p->weight / SAMPLES;
		at[n][1] = p->y / p->weight / SAMPLES;
		p->weight = 0;
		if (best < HUES) { // the next one is better a different colour than a shade of this one
			bins[(best + 1) % HUES].weight *= NEXT_DOOR;
			bins[(best + HUES - 1) % HUES].weight *= NEXT_DOOR;
		}
		n++;
	}
	if (!n) {
		return false;
	}
	fill_up(out, n);
	for (int i = n; i < COLOURFIELD_PATCHES; i++) { // opposite the colour it was made from
		at[i][0] = 1 - at[i % n][0];
		at[i][1] = 1 - at[i % n][1];
	}
	settle_in_corners(out, at);
	return true;
}

void colourfield_mix(const colourfield_colours_t *a, const colourfield_colours_t *b, float t, colourfield_colours_t *out) {
	for (int i = 0; i < COLOURFIELD_PATCHES; i++) {
		for (int k = 0; k < 3; k++) {
			out->c[i][k] = a->c[i][k] + (b->c[i][k] - a->c[i][k]) * t;
		}
	}
}

// ---------------------------------------------------------------------------
// The picture
// ---------------------------------------------------------------------------

#define CELL_SHIFT 3
#define CELL (1 << CELL_SHIFT) // pixels between two nodes of the grid
#define MAX_COLS (1024 / CELL + 2)
#define SOFT 0.075f	   // how wide a patch is before the next one shows
#define FOOT_DIM 0.42f // how much darker the foot of the page is, under the controls

// How far a patch wanders from its corner, in parts of the page, and how many
// seconds each direction takes to come back round. No two alike, so the page
// never repeats itself in a way the eye catches.
static const float ROAM[COLOURFIELD_PATCHES][4] = {
	{0.30f, 0.24f, 29, 41}, {-0.32f, 0.26f, 37, 31}, {0.28f, -0.30f, 43, 33}, {-0.30f, -0.24f, 31, 47}};

static const uint8_t BAYER[8][8] = {
	{0, 32, 8, 40, 2, 34, 10, 42},	  {48, 16, 56, 24, 50, 18, 58, 26}, {12, 44, 4, 36, 14, 46, 6, 38},
	{60, 28, 52, 20, 62, 30, 54, 22}, {3, 35, 11, 43, 1, 33, 9, 41},	{51, 19, 59, 27, 49, 17, 57, 25},
	{15, 47, 7, 39, 13, 45, 5, 37},	  {63, 31, 55, 23, 61, 29, 53, 21},
};

// One row of nodes, each channel 0..255 in 8.12 fixed point.
static void node_row(int32_t (*out)[3], int cols, int w, int h, int y, const colourfield_colours_t *f,
					 const float at[COLOURFIELD_PATCHES][2]) {
	float v = (float)y / (float)h;
	float aspect = (float)h / (float)w;
	float down = v < 0 ? 0 : (v > 1 ? 1 : v);
	float dim = (1 - FOOT_DIM * down * down) * 4096.0f;
	float dy2[COLOURFIELD_PATCHES];
	for (int j = 0; j < COLOURFIELD_PATCHES; j++) {
		float dy = (v - at[j][1]) * aspect * 0.75f; // patches a little taller than wide
		dy2[j] = dy * dy + SOFT;
	}
	for (int x = 0; x < cols; x++) {
		float u = (float)(x * CELL) / (float)w;
		float r = 0, g = 0, b = 0, sum = 0;
		for (int j = 0; j < COLOURFIELD_PATCHES; j++) {
			float dx = u - at[j][0];
			float k = 1.0f / (dx * dx + dy2[j]);
			k *= k;
			r += f->c[j][0] * k;
			g += f->c[j][1] * k;
			b += f->c[j][2] * k;
			sum += k;
		}
		float k = dim / sum;
		out[x][0] = (int32_t)(r * k);
		out[x][1] = (int32_t)(g * k);
		out[x][2] = (int32_t)(b * k);
	}
}

void colourfield_render(uint16_t *dst, int w, int h, int y0, int y1, const colourfield_colours_t *colours, float seconds) {
	int cols = w / CELL + 2;
	if (!dst || w <= 0 || h <= 0 || cols > MAX_COLS) {
		return;
	}
	float at[COLOURFIELD_PATCHES][2];
	for (int j = 0; j < COLOURFIELD_PATCHES; j++) {
		// (1 - cos) / 2: out from the corner and back, never off the page.
		at[j][0] = HOME[j][0] + ROAM[j][0] * (1 - cosf(seconds * 6.2832f / ROAM[j][2])) * 0.5f;
		at[j][1] = HOME[j][1] + ROAM[j][1] * (1 - cosf(seconds * 6.2832f / ROAM[j][3])) * 0.5f;
	}

	int32_t rows[2][MAX_COLS][3];
	int32_t(*above)[3] = rows[0], (*below)[3] = rows[1];
	int have = -1;
	for (int y = y0; y < y1; y++) {
		int cell = y >> CELL_SHIFT, fy = y & (CELL - 1);
		if (cell != have) {
			if (have >= 0 && cell == have + 1) {
				int32_t(*t)[3] = above;
				above = below;
				below = t;
			} else {
				node_row(above, cols, w, h, cell * CELL, colours, at);
			}
			node_row(below, cols, w, h, (cell + 1) * CELL, colours, at);
			have = cell;
		}
		uint16_t *px = dst + (size_t)y * (size_t)w;
		const uint8_t *bayer = BAYER[y & 7];
		// The dither is half to one step of each channel, in the same 8.12.
		uint32_t d5[8], d6[8];
		for (int i = 0; i < 8; i++) {
			d5[i] = ((uint32_t)bayer[i] * 2 + 1) * (8u << 12) / 128;
			d6[i] = ((uint32_t)bayer[i] * 2 + 1) * (4u << 12) / 128;
		}
		int32_t r = above[0][0] + (((below[0][0] - above[0][0]) * fy) >> CELL_SHIFT);
		int32_t g = above[0][1] + (((below[0][1] - above[0][1]) * fy) >> CELL_SHIFT);
		int32_t b = above[0][2] + (((below[0][2] - above[0][2]) * fy) >> CELL_SHIFT);
		for (int x = 0, c = 1; x < w; c++) {
			int32_t r2 = above[c][0] + (((below[c][0] - above[c][0]) * fy) >> CELL_SHIFT);
			int32_t g2 = above[c][1] + (((below[c][1] - above[c][1]) * fy) >> CELL_SHIFT);
			int32_t b2 = above[c][2] + (((below[c][2] - above[c][2]) * fy) >> CELL_SHIFT);
			int32_t dr = (r2 - r) >> CELL_SHIFT, dg = (g2 - g) >> CELL_SHIFT, db = (b2 - b) >> CELL_SHIFT;
			for (int i = 0; i < CELL && x < w; i++, x++) {
				// Patches are toned well under full, so the dither cannot carry
				// a channel past its last step.
				px[x] = (uint16_t)((((uint32_t)r + d5[i]) >> 15 << 11) | (((uint32_t)g + d6[i]) >> 14 << 5) |
								   (((uint32_t)b + d5[i]) >> 15));
				r += dr;
				g += dg;
				b += db;
			}
			r = r2;
			g = g2;
			b = b2;
		}
	}
}

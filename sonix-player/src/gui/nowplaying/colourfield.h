#ifndef COLOURFIELD_H
#define COLOURFIELD_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl/lvgl.h"

// A background made of a sleeve's own colours: four soft patches that melt
// into each other, and that can drift slowly around the page.
//
// The patches are worked out on a coarse grid and spread over the page with an
// ordered dither, so a frame costs a handful of integer operations a pixel and
// the gradients do not band on a 16-bit panel. Nothing is blurred.

#define COLOURFIELD_PATCHES 4

typedef struct {
	float c[COLOURFIELD_PATCHES][3]; // red, green, blue, 0..255
} colourfield_colours_t;

// The colours of a sleeve (RGB565), each toned so that white writing reads on
// it, in the order of the patches: top left, top right, bottom left, bottom
// right, each near the part of the sleeve it was found in. False when there is
// no picture to look at.
bool colourfield_from_cover(const lv_image_dsc_t *cover, colourfield_colours_t *out);

// The same from a single colour, for a track with no sleeve.
void colourfield_from_colour(uint32_t rgb, colourfield_colours_t *out);

// `t` of the way (0..1) from one set of colours to another.
void colourfield_mix(const colourfield_colours_t *a, const colourfield_colours_t *b, float t, colourfield_colours_t *out);

// Paints rows y0..y1 (exclusive) of a w x h picture. `seconds` is how long the
// patches have been drifting; the same number gives the same picture.
void colourfield_render(uint16_t *dst, int w, int h, int y0, int y1, const colourfield_colours_t *colours, float seconds);

#endif /* COLOURFIELD_H */

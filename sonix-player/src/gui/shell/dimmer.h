#ifndef DIMMER_H
#define DIMMER_H

#include <stdint.h>

#include "src/gui/shell/gui.h"

// Extra dim: brightness below the backlight's lowest level.
//
// On some panels (the AP80's among them) the backlight's lowest PWM step is
// still bright in a dark room, and the driver will not go lower without
// switching the light off. Below that step the screen is darkened in
// software instead: a black veil on the system layer, above every page,
// sheet and the screensaver, that takes no touches. It is hidden (and costs
// nothing) while the extra dim is 0.
//
// The brightness sliders (Settings > Screen and the control centre) run one
// continuous range: the left part of the track is the extra dim, the rest is
// the backlight from its lowest to its highest level. The helpers below turn
// a slider position into backlight + veil and back, so both sliders agree.
//
// Saved as "screen"/"extra_dim", 0..100 (0 = off).

void dimmer_init(gui_config_t *cfg);

int dimmer_get(void);			// 0..100
void dimmer_set(int level);		// live, not saved

// Slider range for a backlight with levels 1..max.
void dimmer_slider_range(long max, int32_t *min_out, int32_t *max_out);
// Where the slider stands for the current backlight + extra dim.
int32_t dimmer_slider_position(long max);
// Apply a slider position live (backlight and veil).
void dimmer_slider_apply(int32_t pos, long max);
// Save both values for a slider position (on release).
void dimmer_slider_save(int32_t pos, long max);
// The slider's value label: the backlight percent, or the extra dim.
void dimmer_slider_label(int32_t pos, long max, char *buf, int len);

#endif

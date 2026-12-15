#ifndef PINCH_H
#define PINCH_H

#include <stdbool.h>

// Two fingers moving apart or together on the touch panel.
//
// LVGL follows one finger only, so the panel is read a second time here, beside
// it (never taken from it): when a second finger lands a pinch begins, each
// change of the distance between the two is reported as a ratio to where they
// started, and the pinch ends when either finger lifts. On the simulator the
// mouse wheel and a touchpad's pinch stand in for it.
//
// The callback runs on the interface thread.

typedef enum {
	PINCH_BEGIN,
	PINCH_MOVE, // ratio: the fingers' distance now over their distance at the start
	PINCH_END,
} pinch_phase_t;

typedef void (*pinch_cb_t)(pinch_phase_t phase, float ratio);

// Starts listening (the reader runs only while someone listens). A second call
// replaces the callback.
void pinch_listen(pinch_cb_t cb);

// Stops listening; a pinch under way ends without its PINCH_END.
void pinch_stop(void);

// True from PINCH_BEGIN to PINCH_END.
bool pinch_active(void);

#endif /* PINCH_H */

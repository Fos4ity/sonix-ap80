#ifndef WHEELSCROLL_H
#define WHEELSCROLL_H

#include <stdbool.h>

// The volume wheel as a scroll wheel (keymap_wheel_scrolls(), Settings > Other >
// Keys): one notch moves the list on screen by one row, and turning it quickly
// covers more rows per notch, the more the longer the list is.
//
// Only what is in front is scrolled: an open dialog or menu before the page
// under it. The player and the control centre never scroll this way, so the
// volume stays at hand there.

// One notch, upwards or downwards as the wheel turns in the hand. Returns false
// when there is nothing to scroll, and the wheel should do its usual job. GUI
// thread only.
bool wheelscroll_turn(bool up);

#endif /* WHEELSCROLL_H */

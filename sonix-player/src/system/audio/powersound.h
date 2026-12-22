#ifndef POWERSOUND_H
#define POWERSOUND_H

#include <stdbool.h>

// A short chime when the player starts and when it switches off
// ([power] sound): one choice, off or one of the sounds.
enum {
	POWERSOUND_OFF = 0,
	POWERSOUND_SOFT,
	POWERSOUND_BELL,
	POWERSOUND_RETRO,
	POWERSOUND_COUNT
};

int powersound_mode(void);
void powersound_set_mode(int mode);

// The start-up chime, on a thread of its own; it gives way to music that
// starts while it plays.
void powersound_startup(void);

// The power-off chime: stops playback and plays it to the end (about a
// second). Called on the way down, before the screen goes dark.
void powersound_shutdown(void);

// Plays a sound once, for the settings page. False while music is playing.
bool powersound_preview(int mode);

#endif

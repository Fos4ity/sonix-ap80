#include "powersound.h"

#include "src/system/audio/audio.h"
#include "src/system/core/config.h"

#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A short tone sequence played through the external-output path, like the
// game sounds. Synthesised here, so there is no file to ship or lose.
//
// The DAC mutes for a moment at the start of every stream, so the notes come
// after a lead-in of silence; a short tail lets the last note ring out before
// the stream closes. The level is well under full scale and then follows the
// player's volume, so the chime is never louder than the music was.

#define RATE 44100
#define LEAD_IN_MS 450
#define TAIL_MS 120
#define NOTE_MS 150
#define LEVEL 0.16

typedef struct {
	float freq[4];
	int count;
	float decay;	   // per-second exponential decay of each note
	bool square;	   // a soft square wave instead of a sine with an overtone
} chime_t;

// Index 1..POWERSOUND_COUNT-1, the "on" sequence; "off" is played backwards.
static const chime_t CHIMES[POWERSOUND_COUNT] = {
	[POWERSOUND_SOFT] = {{523.25f, 659.25f, 783.99f}, 3, 7.0f, false},	// C5 E5 G5
	[POWERSOUND_BELL] = {{880.0f, 1318.51f}, 2, 4.0f, false},			// A5 E6
	[POWERSOUND_RETRO] = {{392.0f, 523.25f, 659.25f, 1046.5f}, 4, 9.0f, true}, // G4 C5 E5 C6
};

int powersound_mode(void) {
	int mode = config_get_int("power", "sound", POWERSOUND_OFF);
	return (mode >= 0 && mode < POWERSOUND_COUNT) ? mode : POWERSOUND_OFF;
}

void powersound_set_mode(int mode) {
	if (mode < 0 || mode >= POWERSOUND_COUNT) {
		mode = POWERSOUND_OFF;
	}
	config_set_int("power", "sound", mode);
	config_save();
}

// The whole sound, lead-in and tail included, as interleaved stereo s16.
static int16_t *render(int mode, bool on, size_t *frames_out) {
	const chime_t *c = &CHIMES[mode];
	size_t lead = (size_t)RATE * LEAD_IN_MS / 1000;
	size_t note = (size_t)RATE * NOTE_MS / 1000;
	size_t ring = (size_t)RATE * 6 / 10; // the last note's own length
	size_t tail = (size_t)RATE * TAIL_MS / 1000;
	size_t frames = lead + note * (size_t)(c->count - 1) + ring + tail;
	int16_t *pcm = calloc(frames * 2, sizeof(int16_t));
	if (!pcm) {
		return NULL;
	}
	for (int n = 0; n < c->count; n++) {
		float f = c->freq[on ? n : c->count - 1 - n];
		size_t start = lead + note * (size_t)n;
		size_t len = (n == c->count - 1) ? ring : note * 3;
		for (size_t i = 0; i < len && start + i < frames - tail; i++) {
			double t = (double)i / RATE;
			double env = exp(-c->decay * t);
			// A few milliseconds of attack, so no note starts with a click.
			if (i < RATE / 200) {
				env *= (double)i / (RATE / 200);
			}
			double phase = 2.0 * M_PI * f * t;
			double v = c->square ? tanh(3.0 * sin(phase)) * 0.6 : sin(phase) + 0.25 * sin(2.0 * phase);
			double sample = v * env * LEVEL * 32767.0;
			size_t at = (start + i) * 2;
			double mixed = pcm[at] + sample;
			if (mixed > 32767.0) mixed = 32767.0;
			if (mixed < -32768.0) mixed = -32768.0;
			pcm[at] = pcm[at + 1] = (int16_t)mixed;
		}
	}
	*frames_out = frames;
	return pcm;
}

// Writes the sound out and closes the stream. `yielding` gives way to music
// that starts meanwhile (the start-up chime must never hold up a resumed
// track); the power-off one is played after the music has been stopped.
static void play(int mode, bool on, bool yielding) {
	size_t frames = 0;
	int16_t *pcm = render(mode, on, &frames);
	if (!pcm) {
		return;
	}
	bool open = yielding ? audio_external_begin_yielding(RATE, 2, 16, 200) : audio_external_begin_latency(RATE, 2, 16, 200);
	if (!open) {
		fprintf(stderr, "powersound: no output; nothing played\n");
		free(pcm);
		return;
	}
	const size_t chunk = RATE / 50; // 20 ms
	for (size_t at = 0; at < frames; at += chunk) {
		if (yielding && audio_external_wanted()) {
			break;
		}
		size_t n = frames - at < chunk ? frames - at : chunk;
		if (audio_external_write(pcm + at * 2, (int)n) <= 0) {
			break;
		}
	}
	audio_external_end();
	free(pcm);
}

static void *startup_main(void *arg) {
	(void)arg;
	int mode = powersound_mode();
	if (mode != POWERSOUND_OFF && audio_get_status() != AUDIO_STATUS_PLAYING) {
		play(mode, true, true);
	}
	return NULL;
}

void powersound_startup(void) {
	if (powersound_mode() == POWERSOUND_OFF) {
		return;
	}
	pthread_t thread;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	if (pthread_create(&thread, &attr, startup_main, NULL) != 0) {
		fprintf(stderr, "powersound: no thread for the start-up sound\n");
	}
	pthread_attr_destroy(&attr);
}

void powersound_shutdown(void) {
	int mode = powersound_mode();
	if (mode == POWERSOUND_OFF) {
		return;
	}
	audio_stop();
	play(mode, false, false);
}

typedef struct {
	int mode;
} preview_t;

static void *preview_main(void *arg) {
	preview_t *p = arg;
	play(p->mode, true, true);
	free(p);
	return NULL;
}

bool powersound_preview(int mode) {
	if (mode <= POWERSOUND_OFF || mode >= POWERSOUND_COUNT) {
		return true;
	}
	if (audio_get_status() == AUDIO_STATUS_PLAYING) {
		return false;
	}
	preview_t *p = malloc(sizeof(*p));
	if (!p) {
		return true;
	}
	p->mode = mode;
	pthread_t thread;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	if (pthread_create(&thread, &attr, preview_main, p) != 0) {
		free(p);
	}
	pthread_attr_destroy(&attr);
	return true;
}

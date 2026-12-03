#ifndef TUBESIM_H
#define TUBESIM_H

#include <stdbool.h>
#include <stdint.h>

// Sound character: a valve-amplifier and a "bright" voicing done in software,
// with an optional analog noise floor underneath.
//
// Tube:   a warm tilt (mid-bass and lower mids up, the top softened) and a
//         valve voicing (see tubesim_set_valve) that adds mostly second-order
//         harmonics, at hi-fi amplifier levels, on a level-calibrated signal.
// Bright: a lively tilt (presence and air up, a little punch low down), a
//         frequency curve only.
// Noise:  hiss (soft, slightly dark white noise, independent per channel) and
//         mains hum (50 Hz with its 100 and 150 Hz harmonics, same in both
//         channels), each with its own level. Only heard while music plays.
//
// Settings live in [sound] tube_mode, tube_drive, tube_tone, tube_hiss and
// tube_hum. All levels are 0..100.

enum {
	TUBESIM_OFF = 0,
	TUBESIM_TUBE = 1,
	TUBESIM_BRIGHT = 2,
	TUBESIM_MODES
};

// Whether "Sound character" is offered at all. 0 while the voicings are
// still being tuned: the row in Music, the control-centre button and the
// processing itself are all gone, whatever the settings file says, so a card
// that had it on plays clean. The settings stay in the file for later.
#define TUBESIM_AVAILABLE 1

void tubesim_init(void);

// Which voicing the Tube mode uses: 0 Hi-fi SET (a 12AU7 triode model set
// by measurements of single-ended hi-fi amplifiers), 1 Airwindows Tube2. Saved
// as [sound] tube_voice.
#define TUBESIM_VALVES 2
void tubesim_set_valve(int v);
int tubesim_get_valve(void);
const char *tubesim_valve_name(int v);
const char *tubesim_valve_alias(int v);

void tubesim_set_mode(int mode);
// Off, or back on in the voicing used last (Tube the first time).
void tubesim_toggle(void);
int tubesim_get_mode(void);
void tubesim_set_drive(int percent); // harmonics / saturation
int tubesim_get_drive(void);
void tubesim_set_tone(int percent); // how strong the voicing curve is
int tubesim_get_tone(void);
void tubesim_set_hiss(int percent); // 0 = none
int tubesim_get_hiss(void);
void tubesim_set_hum(int percent); // 0 = none
int tubesim_get_hum(void);
// The default sound: Tube, Hi-fi SET voicing, with the default drive and tone, no hiss
// and no hum.
void tubesim_reset(void);

// Level of the processed signal over the last block, 0..1, smoothed: for the
// page's glowing valve. Cheap to read from the GUI thread.
float tubesim_level(void);

void tubesim_process(short *frames, int frame_count, int channels, int sample_rate);
void tubesim_process_s32(int32_t *frames, int frame_count, int channels, int sample_rate);

#endif

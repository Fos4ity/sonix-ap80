/*
 * Sound character for Sonix: a valve-amplifier voicing, a bright voicing and
 * an optional analog noise floor (hiss and mains hum). See tubesim.h.
 *
 * Everything runs in float on blocks of PASS frames, in the same place of the
 * chain as the Rockbox effects (after the equalisers, before the stereo
 * effects and the balance).
 */
#include "src/system/audio/tubesim.h"

#include "src/system/core/config.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAXCH 2
#define PASS 512
#define NFILT 3

#define DEF_DRIVE 40
#define DEF_TONE 60

typedef struct {
	float b0, b1, b2, a1, a2;
	float z1[MAXCH], z2[MAXCH];
} bq_t;

static volatile int mode, drive = DEF_DRIVE, tone = DEF_TONE, hiss, hum;
static volatile int settings_version = 1;
static int built_version, built_rate, built_mode = -1;

static bq_t filt[NFILT];
static int nfilt;
static float precut = 1.0f;
static float k2, k3;					 // transfer curve: x + k2 x^2 + k3 x^3
static float dc_r, dc_x[MAXCH], dc_y[MAXCH]; // DC blocker after the even curve
static float hiss_amp, hiss_lp, hiss_z[MAXCH];
static float hum_amp, hum_c = 1.0f, hum_s, hum_cw, hum_sw;
static uint32_t rng = 0x2545F491u;
static volatile float level_now;
static float buf[PASS * MAXCH];

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

void tubesim_init(void) {
	mode = clampi((int)config_get_int("sound", "tube_mode", TUBESIM_OFF), 0, TUBESIM_MODES - 1);
	drive = clampi((int)config_get_int("sound", "tube_drive", DEF_DRIVE), 0, 100);
	tone = clampi((int)config_get_int("sound", "tube_tone", DEF_TONE), 0, 100);
	hiss = clampi((int)config_get_int("sound", "tube_hiss", 0), 0, 100);
	hum = clampi((int)config_get_int("sound", "tube_hum", 0), 0, 100);
	settings_version++;
}

void tubesim_set_mode(int m) {
	mode = clampi(m, 0, TUBESIM_MODES - 1);
	config_set_int("sound", "tube_mode", mode);
	settings_version++;
}
int tubesim_get_mode(void) { return mode; }
void tubesim_set_drive(int v) { drive = clampi(v, 0, 100); config_set_int("sound", "tube_drive", drive); settings_version++; }
int tubesim_get_drive(void) { return drive; }
void tubesim_set_tone(int v) { tone = clampi(v, 0, 100); config_set_int("sound", "tube_tone", tone); settings_version++; }
int tubesim_get_tone(void) { return tone; }
void tubesim_set_hiss(int v) { hiss = clampi(v, 0, 100); config_set_int("sound", "tube_hiss", hiss); settings_version++; }
int tubesim_get_hiss(void) { return hiss; }
void tubesim_set_hum(int v) { hum = clampi(v, 0, 100); config_set_int("sound", "tube_hum", hum); settings_version++; }
int tubesim_get_hum(void) { return hum; }

void tubesim_reset(void) {
	tubesim_set_drive(DEF_DRIVE);
	tubesim_set_tone(DEF_TONE);
	tubesim_set_hiss(0);
	tubesim_set_hum(0);
}

float tubesim_level(void) {
#ifdef HOST_BUILD
	// Simulator: no sound card, so a fixed level can be asked for.
	const char *fake = getenv("SONIX_TEST_TUBE_LEVEL");
	if (fake) return (float)atof(fake);
#endif
	return level_now;
}

// RBJ cookbook biquads.
static void peak(bq_t *f, double fc, double q, double db, double fs) {
	double A = pow(10.0, db / 40.0), w = 2 * M_PI * fc / fs, cs = cos(w), al = sin(w) / (2 * q);
	double a0 = 1 + al / A;
	f->b0 = (float)((1 + al * A) / a0);
	f->b1 = (float)((-2 * cs) / a0);
	f->b2 = (float)((1 - al * A) / a0);
	f->a1 = (float)((-2 * cs) / a0);
	f->a2 = (float)((1 - al / A) / a0);
}

static void shelf(bq_t *f, bool high, double fc, double db, double fs) {
	double A = pow(10.0, db / 40.0), w = 2 * M_PI * fc / fs, cs = cos(w), sn = sin(w);
	double al = sn / 2 * sqrt(2.0); // shelf slope 1
	double sa = 2 * sqrt(A) * al, b0, b1, b2, a0, a1, a2;
	if (high) {
		b0 = A * ((A + 1) + (A - 1) * cs + sa);
		b1 = -2 * A * ((A - 1) + (A + 1) * cs);
		b2 = A * ((A + 1) + (A - 1) * cs - sa);
		a0 = (A + 1) - (A - 1) * cs + sa;
		a1 = 2 * ((A - 1) - (A + 1) * cs);
		a2 = (A + 1) - (A - 1) * cs - sa;
	} else {
		b0 = A * ((A + 1) - (A - 1) * cs + sa);
		b1 = 2 * A * ((A - 1) - (A + 1) * cs);
		b2 = A * ((A + 1) - (A - 1) * cs - sa);
		a0 = (A + 1) + (A - 1) * cs + sa;
		a1 = -2 * ((A - 1) + (A + 1) * cs);
		a2 = (A + 1) + (A - 1) * cs - sa;
	}
	f->b0 = (float)(b0 / a0);
	f->b1 = (float)(b1 / a0);
	f->b2 = (float)(b2 / a0);
	f->a1 = (float)(a1 / a0);
	f->a2 = (float)(a2 / a0);
}

// Percent of a noise slider to a linear amplitude (full scale = 1): 1 % sits
// near the floor of a good amplifier, 100 % is plainly audible in quiet passages.
static float noise_amp(int percent, float floor_db) {
	if (percent <= 0) return 0.0f;
	return powf(10.0f, (floor_db + 0.4f * (float)percent) / 20.0f);
}

static void rebuild(int rate) {
	double fs = rate, a = tone / 100.0, d = drive / 100.0;
	nfilt = 0;
	if (mode == TUBESIM_TUBE) {
		// Fuller mid-bass and lower mids, a softer top.
		peak(&filt[nfilt++], 120, 0.7, 3.0 * a, fs);
		peak(&filt[nfilt++], 450, 0.9, 1.5 * a, fs);
		shelf(&filt[nfilt++], true, 5000, -3.0 * a, fs);
		precut = (float)pow(10.0, (-2.0 * a) / 20.0);
		// Mostly second harmonic, a touch of third that rounds the peaks.
		k2 = (float)(0.30 * d);
		k3 = (float)(-0.10 * d);
	} else if (mode == TUBESIM_BRIGHT) {
		// A little low punch, presence for the vocals, more air.
		shelf(&filt[nfilt++], false, 90, 1.5 * a, fs);
		peak(&filt[nfilt++], 2800, 1.0, 2.0 * a, fs);
		shelf(&filt[nfilt++], true, 8000, 2.5 * a, fs);
		precut = (float)pow(10.0, (-2.5 * a) / 20.0);
		k2 = 0.0f;
		k3 = (float)(-0.15 * d);
	}
	dc_r = (float)(1.0 - 2 * M_PI * 8.0 / fs); // 8 Hz
	hiss_amp = noise_amp(hiss, -90.0f);
	hiss_lp = (float)(1.0 - exp(-2 * M_PI * 7000.0 / fs)); // a slightly dark hiss
	hum_amp = noise_amp(hum, -92.0f);
	hum_cw = (float)cos(2 * M_PI * 50.0 / fs);
	hum_sw = (float)sin(2 * M_PI * 50.0 / fs);
	if (rate != built_rate || mode != built_mode) {
		for (int i = 0; i < NFILT; i++) memset(filt[i].z1, 0, sizeof(filt[i].z1)), memset(filt[i].z2, 0, sizeof(filt[i].z2));
		memset(dc_x, 0, sizeof(dc_x));
		memset(dc_y, 0, sizeof(dc_y));
	}
	built_rate = rate;
	built_mode = mode;
}

static void biquad(bq_t *f, int n, int ch) {
	for (int c = 0; c < ch; c++) {
		float z1 = f->z1[c], z2 = f->z2[c];
		for (int i = 0; i < n; i++) {
			float x = buf[i * ch + c];
			float y = f->b0 * x + z1;
			z1 = f->b1 * x - f->a1 * y + z2;
			z2 = f->b2 * x - f->a2 * y;
			buf[i * ch + c] = y;
		}
		f->z1[c] = z1;
		f->z2[c] = z2;
	}
}

static inline float white(void) {
	rng ^= rng << 13;
	rng ^= rng >> 17;
	rng ^= rng << 5;
	return (float)(int32_t)rng * (1.0f / 2147483648.0f);
}

// Above the knee the curve bends smoothly towards full scale instead of
// clipping.
static inline float knee(float y) {
	const float k = 0.85f, room = 1.0f - k;
	float m = y < 0 ? -y : y;
	if (m <= k) return y;
	float over = (m - k) / room;
	m = k + room * (over / (1.0f + over));
	return y < 0 ? -m : m;
}

static void run(int n, int ch) {
	float pc = precut;
	for (int i = 0; i < n * ch; i++) buf[i] *= pc;
	for (int k = 0; k < nfilt; k++) biquad(&filt[k], n, ch);

	float c2 = k2, c3 = k3, r = dc_r, peakv = 0.0f;
	for (int c = 0; c < ch; c++) {
		float px = dc_x[c], py = dc_y[c];
		for (int i = 0; i < n; i++) {
			float x = buf[i * ch + c], e = x * x;
			float y = x + c2 * e + c3 * x * e;
			if (c2 != 0.0f) {
				// The even term shifts the average with the loudness: take it out.
				float o = y - px + r * py;
				px = y;
				py = o;
				y = o;
			}
			y = knee(y);
			float m = y < 0 ? -y : y;
			if (m > peakv) peakv = m;
			buf[i * ch + c] = y;
		}
		dc_x[c] = px;
		dc_y[c] = py;
	}

	if (hiss_amp > 0.0f) {
		float lp = hiss_lp, amp = hiss_amp * 1.7f; // the low-pass takes some level away
		for (int c = 0; c < ch; c++) {
			float z = hiss_z[c];
			for (int i = 0; i < n; i++) {
				z += lp * (white() - z);
				buf[i * ch + c] += z * amp;
			}
			hiss_z[c] = z;
		}
	}
	if (hum_amp > 0.0f) {
		float hc = hum_c, hs = hum_s, cw = hum_cw, sw = hum_sw, amp = hum_amp;
		for (int i = 0; i < n; i++) {
			// 50 Hz from a rotating phasor; 100 and 150 Hz from it by Chebyshev.
			float h1 = hc, h2 = 2 * hc * hc - 1, h3 = (4 * hc * hc - 3) * hc;
			float v = amp * (0.55f * h1 + 0.35f * h2 + 0.10f * h3);
			for (int c = 0; c < ch; c++) buf[i * ch + c] += v;
			float nc = hc * cw - hs * sw;
			hs = hs * cw + hc * sw;
			hc = nc;
		}
		// Keep the phasor on the unit circle.
		float g = 1.0f / sqrtf(hc * hc + hs * hs);
		hum_c = hc * g;
		hum_s = hs * g;
	}

	float l = level_now;
	level_now = peakv > l ? peakv : l * 0.92f + peakv * 0.08f;
}

static bool prepare(int frames, int ch, int rate) {
	if (mode == TUBESIM_OFF || frames <= 0 || rate <= 0 || ch < 1 || ch > MAXCH) {
		level_now = 0.0f;
		return false;
	}
	if (built_version != settings_version || built_rate != rate || built_mode != mode) {
		built_version = settings_version;
		rebuild(rate);
	}
	return true;
}

void tubesim_process(short *frames, int frame_count, int channels, int sample_rate) {
	if (!prepare(frame_count, channels, sample_rate)) return;
	const float in_scale = 1.0f / 32768.0f;
	for (int done = 0; done < frame_count; done += PASS) {
		int n = frame_count - done < PASS ? frame_count - done : PASS;
		short *in = frames + (size_t)done * channels;
		for (int i = 0; i < n * channels; i++) buf[i] = in[i] * in_scale;
		run(n, channels);
		for (int i = 0; i < n * channels; i++) {
			float x = buf[i] * 32768.0f;
			if (x > 32767.0f) x = 32767.0f;
			if (x < -32768.0f) x = -32768.0f;
			in[i] = (short)(x >= 0 ? x + 0.5f : x - 0.5f);
		}
	}
}

void tubesim_process_s32(int32_t *frames, int frame_count, int channels, int sample_rate) {
	if (!prepare(frame_count, channels, sample_rate)) return;
	const float in_scale = 1.0f / 2147483648.0f;
	for (int done = 0; done < frame_count; done += PASS) {
		int n = frame_count - done < PASS ? frame_count - done : PASS;
		int32_t *in = frames + (size_t)done * channels;
		for (int i = 0; i < n * channels; i++) buf[i] = (float)in[i] * in_scale;
		run(n, channels);
		for (int i = 0; i < n * channels; i++) {
			float x = buf[i];
			if (x > 0.99999994f) x = 0.99999994f;
			if (x < -1.0f) x = -1.0f;
			in[i] = (int32_t)(x * 2147483648.0f);
		}
	}
}

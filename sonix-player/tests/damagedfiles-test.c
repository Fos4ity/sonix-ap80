// Files whose own tables are wrong, through the readers that take them: each must
// come to an end, stay inside its buffers and ask for no more memory than the file
// is worth. And ReplayGain at its loudest, which must clip and not fold over.
#include "src/system/audio/replaygain.h"
#include "src/system/decode/alacdec.h"
#include "src/system/decode/apedec.h"
#include "src/system/decode/dsd.h"
#include "src/system/decode/mp4.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

long config_get_int(const char *section, const char *key, long fallback) {
	return (void)section, (void)fallback, strcmp(key, "replaygain") == 0 ? REPLAYGAIN_TRACK : 0;
}
void config_set_int(const char *section, const char *key, long value) { (void)section, (void)key, (void)value; }
bool config_save(void) { return true; }

static int wrong;
static void check(bool ok, const char *what) {
	printf("%s: %s\n", ok ? "ok" : "WRONG", what);
	fflush(stdout);
	wrong += !ok;
}

// --- writing a file ---------------------------------------------------------

static unsigned char f[1 << 21];
static size_t n;
static char path[512];

static void raw(const void *p, size_t len) { memcpy(f + n, p, len), n += len; }
static void zero(size_t len) { memset(f + n, 0, len), n += len; }
static void b16(uint32_t v) { raw((unsigned char[]){v >> 8, v}, 2); }
static void b32(uint32_t v) { b16(v >> 16), b16(v & 0xFFFF); }
static void b64(uint64_t v) { b32((uint32_t)(v >> 32)), b32((uint32_t)v); }
static void l16(uint32_t v) { raw((unsigned char[]){v, v >> 8}, 2); }
static void l32(uint32_t v) { l16(v & 0xFFFF), l16(v >> 16); }
static size_t open_box(const char *type) {
	size_t at = n;
	b32(0), raw(type, 4);
	return at;
}
static void close_box(size_t at) {
	size_t end = n;
	n = at, b32((uint32_t)(end - at)), n = end;
}
static const char *file(void) {
	FILE *out = fopen(path, "wb");
	fwrite(f, 1, n, out);
	fclose(out);
	return path;
}

// --- MP4 --------------------------------------------------------------------

static const unsigned char MONO_COOKIE[24] = {0, 0, 0, 64, 0, 16, 40, 10, 14, 1, 0, 255, [20] = 0, 0, 0xAC, 0x44};

// One ALAC track in one chunk: `count` samples of `uniform` bytes, or of the one
// size given when `uniform` is 0.
static void mp4(uint32_t count, uint32_t uniform, uint32_t size) {
	n = 0;
	size_t moov = open_box("moov"), trak = open_box("trak"), mdia = open_box("mdia");
	size_t b = open_box("mdhd");
	zero(12), b32(44100), b32(44100), zero(12), close_box(b);
	b = open_box("hdlr");
	zero(8), raw("soun", 4), zero(8), close_box(b);
	size_t stbl = open_box("stbl"), stsd = open_box("stsd");
	b32(0), b32(1);
	size_t entry = open_box("alac");
	zero(16), b16(1), b16(16), b32(0), b32(44100u << 16);
	b = open_box("alac");
	b32(0), raw(MONO_COOKIE, 24), close_box(b), close_box(entry), close_box(stsd);
	b = open_box("stts");
	b32(0), b32(1), b32(count), b32(64), close_box(b);
	b = open_box("stsc");
	b32(0), b32(1), b32(1), b32(0xFFFFFFFF), b32(1), close_box(b);
	b = open_box("stsz");
	b32(0), b32(uniform), b32(count);
	if (!uniform) b32(size);
	close_box(b);
	b = open_box("stco");
	b32(0), b32(1), b32(0), close_box(b);
	close_box(stbl), close_box(mdia), close_box(trak), close_box(moov);
}

static void mp4_files(void) {
	static unsigned char out[64];

	mp4(1, 0, 8);
	mp4_file_t *m = mp4_open(file());
	check(m && mp4_read_audio_frame(m, 0, out, sizeof(out)) == 8, "mp4: a sound file is read");
	mp4_close(m);

	mp4(1, 0, 0x80000010u);
	m = mp4_open(file());
	check(!m || mp4_read_audio_frame(m, 0, out, sizeof(out)) == 0, "mp4: a frame longer than the file is no frame");
	mp4_close(m);

	mp4(0xFFFFFFF0u, 4, 0);
	m = mp4_open(file());
	clock_t t = clock();
	for (int i = 0; m && i < 20; i++) {
		mp4_read_audio_frame(m, 0xF0000000u - (uint32_t)i * 2, out, sizeof(out));
	}
	check((double)(clock() - t) / CLOCKS_PER_SEC < 1.0, "mp4: more frames than the file has room for are not walked");
	check(m && mp4_audio_frame_count(m) <= n / 4, "mp4: nor counted");
	mp4_close(m);

	// A box whose length brings its end back round to its own start.
	n = 0;
	size_t ftyp = open_box("ftyp");
	zero(8), close_box(ftyp);
	b32(1), raw("free", 4), b64(0xFFFFFFFFFFFFFFF0ull), zero(32);
	m = mp4_open(file());
	check(!m, "mp4: a box longer than the file ends the reading");
	mp4_close(m);
}

// --- DSD --------------------------------------------------------------------

static void dff(uint64_t extra_chunk, size_t bytes) {
	n = 0;
	raw("FRM8", 4), b64(4096), raw("DSD ", 4);
	raw("PROP", 4), b64(4 + 16 + 14), raw("SND ", 4);
	raw("FS  ", 4), b64(4), b32(2822400);
	raw("CHNL", 4), b64(2), b16(2);
	if (extra_chunk) raw("COMT", 4), b64(extra_chunk);
	raw("DSD ", 4), b64(bytes), memset(f + n, 0x69, bytes), n += bytes;
}

static void dsd_files(void) {
	static int32_t out[2 * 4096];

	dff(0, 2 * 101);
	dsd_file_t *d = dsd_open(file());
	check(d && dsd_read(d, 4096, out) == 50, "dsd: an odd byte at the end is left out");
	dsd_close(d);

	dff(0ull - 12, 2 * 100); // leads back to its own header
	d = dsd_open(file());
	check(!d, "dsd: a chunk longer than the file ends the reading");
	dsd_close(d);
}

// --- Monkey's Audio ---------------------------------------------------------

static void ape_files(void) {
	uint32_t frames = 200000;
	n = 0;
	raw("MAC ", 4), l16(3990), l16(0), l32(52), l32(24), l32(frames * 4), zero(52 - 20);
	l16(2000), l16(0), l32(73728 * 4), l32(1000), l32(frames), l16(16), l16(2), l32(44100);
	zero(frames * 4 + 64);
	apedec_t *a = apedec_open(file());
	check(!a, "ape: more frames than the file has room for are refused");
	apedec_close(a);
}

// --- ALAC -------------------------------------------------------------------

static void alac_frame(void) {
	static unsigned char au[4 + 64 * 4 + 16];
	static int32_t out[64];
	memset(au, 0, sizeof(au));
	au[0] = 0x20;			// a stereo frame,
	au[2] = 0x02;			// not compressed, in a file that says mono
	alacdec_t *a = alacdec_open(MONO_COOKIE, sizeof(MONO_COOKIE));
	check(a && alacdec_decode(a, au, sizeof(au), out, 64) == 64, "alac: a stereo frame in a mono file stays inside");
	alacdec_close(a);
}

// --- ReplayGain -------------------------------------------------------------

static void loudest(void) {
	static song_metadata_t meta;
	meta.has_track_gain = true;
	meta.track_gain_db = 12.0;
	replaygain_load(&meta);
	short s[4] = {30000, -30000, 20000, 100};
	replaygain_process(s, 2, 2);
	check(s[0] == 32767 && s[1] == -32768 && s[2] == 32767 && s[3] > 390 && s[3] < 402, "replaygain: +12 dB clips and does not fold over");
}

int main(int argc, char **argv) {
	snprintf(path, sizeof(path), "%s/file", argc > 1 ? argv[1] : ".");
	alarm(60); // a reader that never comes back
	loudest();
	mp4_files();
	dsd_files();
	ape_files();
	alac_frame();
	printf("%d wrong\n", wrong);
	return wrong != 0;
}

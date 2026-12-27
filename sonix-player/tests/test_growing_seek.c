// Seeking in a track that is still being written: the decoder has to land on the
// exact frame asked for, refuse what has not arrived, and carry on from where it
// was after a refusal.
//
//   test_growing_seek song.webm|song.mp4
//
// The song is rewritten the way the YouTube Music cache does it, a piece at a
// time, and compared with a decode of the finished file.
#include "src/system/decode/decode.h"
#include "src/system/decode/growfile.h"
#include "src/system/library/mp4adts.h"
#include "src/system/library/webmogg.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...)                                                                                               \
	do {                                                                                                               \
		if (!(cond)) {                                                                                                 \
			failures++;                                                                                                \
			printf("FAIL: " __VA_ARGS__);                                                                              \
			printf("\n");                                                                                              \
		}                                                                                                              \
	} while (0)

#define CHUNK (512 * 1024)
#define WINDOW 4800

static short *whole;
static uint64_t whole_frames;
static short scratch[WINDOW * 2];

// Reads a window and compares it with the finished file at `frame`. An Opus
// decoder started mid-stream settles to nearly, not exactly, the same samples.
static void compare(decoder_t *dec, uint64_t frame, const char *what) {
	static short got[WINDOW * 2];
	uint64_t n = 0;
	while (n < WINDOW) {
		uint64_t r = decoder_read_pcm_frames_s16(dec, WINDOW - n, got + n * 2);
		if (r == 0) {
			break;
		}
		n += r;
	}
	CHECK(n == WINDOW, "%s: %llu frames read at %llu", what, (unsigned long long)n, (unsigned long long)frame);
	double error = 0, power = 0;
	for (uint64_t i = 0; i < n * 2 && frame * 2 + i < whole_frames * 2; i++) {
		double want = whole[frame * 2 + i];
		error += (got[i] - want) * (got[i] - want);
		power += want * want;
	}
	CHECK(power > 0 && error < power * 1e-3, "%s: wrong music at frame %llu (error %.5f)", what,
		  (unsigned long long)frame, power > 0 ? error / power : -1.0);
}

// Nothing arrives while a read waits here, so no read waits.
static bool do_not_wait(void) { return true; }

int main(int argc, char **argv) {
	if (argc < 2) {
		return 2;
	}
	bool opus = strstr(argv[1], ".webm") != NULL;
	FILE *in = fopen(argv[1], "rb");
	if (!in) {
		return 2;
	}
	fseek(in, 0, SEEK_END);
	long size = ftell(in);
	rewind(in);
	uint8_t *data = malloc((size_t)size);
	if (!data || fread(data, 1, (size_t)size, in) != (size_t)size) {
		return 2;
	}
	fclose(in);

	decode_format_t format = opus ? DECODE_FORMAT_OPUS : DECODE_FORMAT_AAC_ADTS;
	const char *full = opus ? "/tmp/growing_full.opus" : "/tmp/growing_full.aac";
	const char *part = opus ? "/tmp/growing_part.opus" : "/tmp/growing_part.aac";

	FILE *out = fopen(full, "wb");
	bool made = opus ? webmogg_convert(data, (size_t)size, out, NULL) == WEBMOGG_OK
					 : mp4adts_convert(data, (size_t)size, out, NULL) == MP4ADTS_OK;
	fclose(out);
	CHECK(made, "the song does not convert");
	decoder_t *dec = decoder_open(full, format);
	if (!made || !dec) {
		printf("FAIL: the finished file does not open\n");
		return 1;
	}
	int rate = decoder_sample_rate(dec);
	uint64_t room = decoder_total_pcm_frames(dec) + (uint64_t)rate;
	whole = malloc(room * 2 * sizeof(short));
	for (uint64_t r; (r = decoder_read_pcm_frames_s16(dec, 4096, whole + whole_frames * 2)) > 0;) {
		whole_frames += r;
	}
	decoder_close(dec);

	out = fopen(part, "wb");
	webmogg_stream_t *webm = opus ? webmogg_stream_begin(out) : NULL;
	mp4adts_stream_t *adts = opus ? NULL : mp4adts_stream_begin(out);
	growfile_announce(part, size);
	growfile_set_reader_abort_cb(do_not_wait);
	dec = NULL;
	uint64_t here = 0;
	for (long at = 0; at < size; at += CHUNK) {
		size_t n = (size_t)(size - at < CHUNK ? size - at : CHUNK);
		bool fed = opus ? webmogg_stream_feed(webm, data + at, n) == WEBMOGG_OK
						: mp4adts_stream_feed(adts, data + at, n) == MP4ADTS_OK;
		CHECK(fed, "feeding at %ld", at);
		fflush(out);
		growfile_progress(part, ftell(out));
		if (!dec) {
			dec = decoder_open(part, format);
			if (!dec) {
				printf("FAIL: the growing file does not open\n");
				return 1;
			}
			CHECK(decoder_total_pcm_frames(dec) == 0, "a length before the end");
			compare(dec, 0, "start");
			here = WINDOW;
		}

		uint64_t reach = decoder_grow_reach(dec, whole_frames * 2);
		CHECK(reach > here && reach <= whole_frames + 4096, "reach %llu", (unsigned long long)reach);
		compare(dec, here, "after looking ahead");
		here += WINDOW;

		if (at + CHUNK < size) {
			CHECK(!decoder_seek_to_frame(dec, reach + (uint64_t)rate * 5), "a seek past what has arrived");
			compare(dec, here, "after a refused seek");
			here += WINDOW;
		}
		const uint64_t targets[] = {reach - WINDOW * 3, reach / 2 + 123, 1000, 0, reach / 3 + 7};
		for (size_t i = 0; i < sizeof(targets) / sizeof(targets[0]); i++) {
			CHECK(decoder_seek_to_frame(dec, targets[i]), "seek to %llu of %llu", (unsigned long long)targets[i],
				  (unsigned long long)reach);
			// An AAC decoder just flushed has no run-up at the very start, so its
			// first frames are not the same, in a finished file either.
			if (opus || targets[i] >= 4096) {
				compare(dec, targets[i], "after a seek");
			} else {
				CHECK(decoder_seek_to_frame(dec, targets[i]) && decoder_read_pcm_frames_s16(dec, WINDOW, scratch) == WINDOW,
					  "reading after a seek to the start");
			}
			here = targets[i] + WINDOW;
		}
	}

	// The download ends while the same decoder is open.
	if (opus) {
		CHECK(webmogg_stream_end(webm) == WEBMOGG_OK, "end");
	} else {
		mp4adts_stream_end(adts);
	}
	fclose(out);
	growfile_finish(part, true);
	uint64_t last = whole_frames - (uint64_t)rate * 2;
	CHECK(decoder_seek_to_frame(dec, last), "seek near the end of the finished file");
	compare(dec, last, "near the end");
	uint64_t left = last + WINDOW;
	static short rest[4096 * 2];
	for (uint64_t r; (r = decoder_read_pcm_frames_s16(dec, 4096, rest)) > 0;) {
		left += r;
	}
	CHECK(left + 4096 > whole_frames && left < whole_frames + 4096, "ends at %llu of %llu", (unsigned long long)left,
		  (unsigned long long)whole_frames);
	decoder_close(dec);

	free(whole);
	free(data);
	remove(full);
	remove(part);
	printf("%s: %s\n", argv[1], failures ? "FAILED" : "ok");
	return failures ? 1 : 0;
}

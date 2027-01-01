// The scan and Detect changes over a real folder: what a card that does not
// answer costs the index, and which files the cue sheets stand for.
#include <assert.h>
#include "src/system/library/library.c"

static char card[400];

// The tags and the other readers of files, which this has no use for.
void metadata_read(const char *path, song_metadata_t *out) {
	(void)path;
	memset(out, 0, sizeof(*out));
}
bool playlist_is_junk_name(const char *name) { return name[0] == '.' && name[1] == '_'; }
bool apedec_probe(const char *path, int *rate, int *bits) { return path && rate && bits && false; }
void thread_be_background(const char *name) { (void)name; }
void thread_be_low_priority(const char *name) { (void)name; }
bool cover_cache_on_card(const char *root) { return root && false; }
void crumb_set(const char *what) { (void)what; }
void file_identity_read(const char *path, file_identity_t *out) { (void)path, (void)out; }
const char *config_path(void) { return "/nonexistent/config.ini"; }
const char *config_get(const char *section, const char *key, const char *fallback) {
	(void)section, (void)key;
	return fallback;
}
long config_get_int(const char *section, const char *key, long fallback) {
	(void)section, (void)key;
	return fallback;
}
bool config_get_bool(const char *section, const char *key, bool fallback) {
	(void)section, (void)key;
	return fallback;
}
const char *audiobookdb_card_root(void) { return NULL; }
int audiobookdb_marked_folders(const char *root, char ***out) {
	(void)root;
	*out = NULL;
	return 0;
}
void audiobookdb_marked_folders_free(char **folders, int count) { (void)folders, (void)count; }
long decode_file_seconds(const char *filepath) { return filepath ? 0 : -1; }
bool has_extension(const char *name, const char *ext) {
	size_t n = strlen(name), m = strlen(ext);
	return n > m && strcasecmp(name + n - m, ext) == 0;
}

static int number(const char *sql) {
	sqlite3_stmt *stmt = NULL;
	assert(sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK && sqlite3_step(stmt) == SQLITE_ROW);
	int n = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);
	return n;
}
static int tracks(void) { return number("SELECT COUNT(*) FROM MEDIA_TABLE"); }

static const char *at(const char *name) {
	static char path[600];
	snprintf(path, sizeof(path), "%s/%s", card, name);
	return path;
}

static void put(const char *name, const void *bytes, size_t size) {
	FILE *f = fopen(at(name), "wb");
	assert(f && fwrite(bytes, 1, size, f) == size);
	fclose(f);
}

static void sheet(const char *name, const char *audio) {
	char text[400];
	int n = snprintf(text, sizeof(text),
					 "TITLE \"Record\"\nFILE \"%s\" WAVE\n  TRACK 01 AUDIO\n    INDEX 01 00:00:00\n"
					 "  TRACK 02 AUDIO\n    INDEX 01 01:00:00\n",
					 audio);
	put(name, text, (size_t)n);
}

// A WAV of ten seconds with a marker at the start and one halfway.
static void marked_wav(const char *name) {
	enum { RATE = 8000, DATA = RATE * 10 };
	static unsigned char wav[12 + 24 + 8 + 4 + 48 + 8 + DATA];
	unsigned char *p = wav;
#define TAG(s) (memcpy(p, s, 4), p += 4)
#define U32(v) (p[0] = (v) & 255, p[1] = (v) >> 8 & 255, p[2] = (v) >> 16 & 255, p[3] = (unsigned)(v) >> 24, p += 4)
#define U16(v) (p[0] = (v) & 255, p[1] = (v) >> 8 & 255, p += 2)
	TAG("RIFF"), U32(sizeof(wav) - 8), TAG("WAVE");
	TAG("fmt "), U32(16), U16(1), U16(1), U32(RATE), U32(RATE), U16(1), U16(8);
	TAG("cue "), U32(4 + 48), U32(2);
	for (unsigned i = 0; i < 2; i++) {
		U32(i + 1), U32(i * RATE * 5), TAG("data"), U32(0), U32(0), U32(i * RATE * 5);
	}
	TAG("data"), U32(DATA);
	put(name, wav, sizeof(wav));
}

static void run(scan_mode_t mode) {
	fflush(stdout);
	assert(scan_launch(card, mode));
	while (scan_running) {
		usleep(1000);
	}
}

static void check_sheets(void) {
	char name[40], audio[40];
	for (int i = 0; i < 20; i++) {
		snprintf(name, sizeof(name), "sheets/disc%02d.cue", i);
		snprintf(audio, sizeof(audio), "disc%02d.wav", i);
		sheet(name, audio);
		snprintf(name, sizeof(name), "sheets/disc%02d.wav", i);
		put(name, "x", 1);
	}
	marked_wav("marked/side.wav");
	run(SCAN_FULL);
	assert(tracks() == 4 + 40 + 2); // the plain files, the sheets' and the markers'

	// A sheet put beside it later is the one that counts.
	sheet("marked/side.cue", "side.wav");
	run(SCAN_UPDATE);
	assert(tracks() == 4 + 40 + 2);
	assert(number("SELECT COUNT(*) FROM MEDIA_TABLE WHERE path LIKE '%side.wav%'") == 0);
	run(SCAN_FULL);
	assert(tracks() == 4 + 40 + 2);

	// Names as the card takes them, whatever their case.
	namelist_t claimed;
	namelist_init(&claimed);
	namelist_add(&claimed, "/card/Album.WAV");
	assert(namelist_has(&claimed, "/card/album.wav") && !namelist_has(&claimed, "/card/album2.wav"));
	namelist_free(&claimed);
}

static void check_unreadable(void) {
	int all = tracks();
	library_playlist_writer_t *w = library_playlist_write_begin("Kept");
	library_playlist_row_t r = {.present = true};
	snprintf(r.path, sizeof(r.path), "%s", at("b/three.mp3"));
	assert(library_playlist_write_row(w, &r) && library_playlist_write_end(w, true));

	// No card, or one that shows nothing: the index is left alone.
	assert(!library_scan_start(at("nowhere")) && !library_scan_start(at("empty")));
	assert(tracks() == all);

	if (geteuid() == 0) {
		return;
	}
	// Names that cannot be looked at, and a folder that cannot be opened: what
	// was in them is not gone.
	static const int MODES[] = {0400, 0};
	for (int i = 0; i < 2; i++) {
		assert(chmod(at("b"), (mode_t)MODES[i]) == 0);
		run(SCAN_UPDATE);
		// The names alone are enough for this one, where the folder gives them.
		assert(tracks() == all && (i == 0 || scan_incomplete));
		run(SCAN_FULL);
		assert(scan_incomplete);
		assert(number("SELECT present FROM \"M3U_Kept\"") == 1);
		assert(chmod(at("b"), 0700) == 0);
		// And found again at the next look, with no scan asked for.
		run(SCAN_UPDATE);
		assert(tracks() == all && !scan_incomplete);
	}
	// While one that is gone is gone.
	assert(unlink(at("b/three.mp3")) == 0);
	run(SCAN_UPDATE);
	assert(tracks() == all - 1);
	assert(number("SELECT present FROM \"M3U_Kept\"") == 0);
}

// Each damaged library stays beside the next.
static void check_damaged(void) {
	for (int i = 0; i < 2; i++) {
		assert(replace_damaged());
	}
	assert(access(at(".local/library.db.damaged"), F_OK) == 0 && access(at(".local/library.db.damaged2"), F_OK) == 0);
	assert(number("SELECT COUNT(*) FROM \"M3U_Kept\"") == 1);
}

int main(int argc, char **argv) {
	assert(argc == 2);
	snprintf(card, sizeof(card), "%s/card", argv[1]);
	static const char *const FOLDERS[] = {"", ".local", "a", "b", "sheets", "marked", "empty"};
	for (size_t i = 0; i < sizeof(FOLDERS) / sizeof(FOLDERS[0]); i++) {
		assert(mkdir(at(FOLDERS[i]), 0777) == 0);
	}
	static const char *const FILES[] = {"a/one.mp3", "a/two.mp3", "b/three.mp3", "b/four.mp3"};
	for (int i = 0; i < 4; i++) {
		put(FILES[i], "x", 1);
	}
	assert(library_open(at(".local/library.db")));
	check_sheets();
	check_unreadable();
	check_damaged();
	library_close();
	puts("libraryscan ok");
	return 0;
}

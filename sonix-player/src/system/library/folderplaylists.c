#include "folderplaylists.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "src/system/core/config.h"
#include "src/system/library/library.h"
#include "src/system/playback/playlist.h"

// The folders looked for when the configuration names none, in this order.
static const char *const DEFAULT_ROOTS[] = {"Playlists", "Music/Playlists", "Playlist"};

// The most files read from one folder playlist. A folder is a playlist, not a
// library; past this the rest is left out rather than the memory.
#define FOLDER_TRACKS_MAX 4000

static bool is_dir(const char *path) {
	struct stat st;
	return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static bool hidden_name(const char *name) { return name[0] == '.' || playlist_is_junk_name(name); }

// `relative` under `base`, one path component at a time, each matched without
// regard to case: a card formatted on one computer and filled on another has
// "playlists" as often as "Playlists". False when some component is missing.
static bool resolve_nocase(const char *base, const char *relative, char *out, size_t out_size) {
	char at[512];
	snprintf(at, sizeof(at), "%s", base);
	const char *part = relative;
	while (*part) {
		while (*part == '/') {
			part++;
		}
		if (!*part) {
			break;
		}
		const char *end = strchr(part, '/');
		size_t len = end ? (size_t)(end - part) : strlen(part);
		DIR *dir = opendir(at);
		if (!dir) {
			return false;
		}
		bool found = false;
		struct dirent *de;
		while ((de = readdir(dir)) != NULL) {
			if (strlen(de->d_name) == len && strncasecmp(de->d_name, part, len) == 0) {
				char next[512];
				snprintf(next, sizeof(next), "%s/%s", at, de->d_name);
				if (is_dir(next)) {
					snprintf(at, sizeof(at), "%s", next);
					found = true;
					break;
				}
			}
		}
		closedir(dir);
		if (!found) {
			return false;
		}
		part += len;
	}
	snprintf(out, out_size, "%s", at);
	return true;
}

bool folderplaylists_root(char *out, unsigned out_size) {
	const char *card = playlist_card_root();
	const char *chosen = config_get("music", "playlist_folder", "");
	if (chosen && chosen[0] == '/') {
		if (!is_dir(chosen)) {
			return false;
		}
		snprintf(out, out_size, "%s", chosen);
		return true;
	}
	if (!card || !card[0]) {
		return false;
	}
	if (chosen && chosen[0]) {
		return resolve_nocase(card, chosen, out, out_size);
	}
	for (size_t i = 0; i < sizeof(DEFAULT_ROOTS) / sizeof(DEFAULT_ROOTS[0]); i++) {
		char candidate[512];
		if (!resolve_nocase(card, DEFAULT_ROOTS[i], candidate, sizeof(candidate))) {
			continue;
		}
		// The backup folder only counts when it holds folders: on most cards
		// it is a handful of .m3u files and nothing else.
		DIR *dir = opendir(candidate);
		bool has_folder = false;
		struct dirent *de;
		while (dir && !has_folder && (de = readdir(dir)) != NULL) {
			if (hidden_name(de->d_name)) {
				continue;
			}
			char child[1024];
			snprintf(child, sizeof(child), "%s/%s", candidate, de->d_name);
			has_folder = is_dir(child);
		}
		if (dir) {
			closedir(dir);
		}
		if (has_folder) {
			snprintf(out, out_size, "%s", candidate);
			return true;
		}
	}
	return false;
}

static int count_playable(const char *path) {
	DIR *dir = opendir(path);
	if (!dir) {
		return 0;
	}
	int n = 0;
	struct dirent *de;
	while ((de = readdir(dir)) != NULL) {
		if (!hidden_name(de->d_name) && playlist_is_playable_file(de->d_name)) {
			n++;
		}
	}
	closedir(dir);
	return n;
}

static int natural_cmp(const char *a, const char *b);

static int by_name(const void *a, const void *b) {
	return natural_cmp(((const folderplaylist_t *)a)->name, ((const folderplaylist_t *)b)->name);
}

int folderplaylists_list(folderplaylist_t *out, int max) {
	char root[512];
	if (!out || max <= 0 || !folderplaylists_root(root, sizeof(root))) {
		return 0;
	}
	DIR *dir = opendir(root);
	if (!dir) {
		return 0;
	}
	int n = 0;
	struct dirent *de;
	while (n < max && (de = readdir(dir)) != NULL) {
		if (hidden_name(de->d_name)) {
			continue;
		}
		folderplaylist_t *f = &out[n];
		snprintf(f->path, sizeof(f->path), "%s/%s", root, de->d_name);
		if (!is_dir(f->path)) {
			continue;
		}
		f->tracks = count_playable(f->path);
		if (f->tracks <= 0) {
			continue;
		}
		snprintf(f->name, sizeof(f->name), "%s", de->d_name);
		n++;
	}
	closedir(dir);
	qsort(out, (size_t)n, sizeof(*out), by_name);
	return n;
}

typedef struct {
	char *name;
} entry_t;

// File names in natural order, numbers by value and letters without regard
// to case: "2 Song" before "10 Song". A playlist folder mixes records, so the
// order is the one its files were named in -- not the albums' track numbers,
// which would put every track 1 first.
static int natural_cmp(const char *a, const char *b) {
	while (*a && *b) {
		if (*a >= '0' && *a <= '9' && *b >= '0' && *b <= '9') {
			while (*a == '0') {
				a++;
			}
			while (*b == '0') {
				b++;
			}
			size_t la = 0, lb = 0;
			while (a[la] >= '0' && a[la] <= '9') {
				la++;
			}
			while (b[lb] >= '0' && b[lb] <= '9') {
				lb++;
			}
			if (la != lb) {
				return la < lb ? -1 : 1;
			}
			int c = strncmp(a, b, la);
			if (c) {
				return c;
			}
			a += la;
			b += lb;
			continue;
		}
		int ca = (unsigned char)*a, cb = (unsigned char)*b;
		if (ca >= 'A' && ca <= 'Z') {
			ca += 'a' - 'A';
		}
		if (cb >= 'A' && cb <= 'Z') {
			cb += 'a' - 'A';
		}
		if (ca != cb) {
			return ca < cb ? -1 : 1;
		}
		a++;
		b++;
	}
	return *a ? 1 : *b ? -1 : 0;
}

static int by_name_natural(const void *a, const void *b) {
	return natural_cmp(((const entry_t *)a)->name, ((const entry_t *)b)->name);
}

void folderplaylists_free(char **list, int count) {
	if (!list) {
		return;
	}
	for (int i = 0; i < count; i++) {
		free(list[i]);
	}
	free(list);
}

// The file name without its extension, as the title of a track the index does
// not know yet.
static char *title_from_name(const char *name) {
	char *title = strdup(name);
	if (title) {
		char *dot = strrchr(title, '.');
		if (dot && dot != title) {
			*dot = '\0';
		}
	}
	return title;
}

int folderplaylists_load(const char *path, char ***paths_out, char ***titles_out, char ***artists_out) {
	*paths_out = NULL;
	*titles_out = NULL;
	if (artists_out) {
		*artists_out = NULL;
	}
	DIR *dir = opendir(path);
	if (!dir) {
		return 0;
	}
	entry_t *entries = NULL;
	int n = 0, cap = 0;
	struct dirent *de;
	while (n < FOLDER_TRACKS_MAX && (de = readdir(dir)) != NULL) {
		if (hidden_name(de->d_name) || !playlist_is_playable_file(de->d_name)) {
			continue;
		}
		if (n == cap) {
			int grown = cap ? cap * 2 : 64;
			entry_t *more = realloc(entries, (size_t)grown * sizeof(*entries));
			if (!more) {
				break;
			}
			entries = more;
			cap = grown;
		}
		entries[n].name = strdup(de->d_name);
		if (entries[n].name) {
			n++;
		}
	}
	closedir(dir);
	if (n == 0) {
		free(entries);
		return 0;
	}

	qsort(entries, (size_t)n, sizeof(*entries), by_name_natural);

	char **paths = calloc((size_t)n, sizeof(*paths));
	char **titles = calloc((size_t)n, sizeof(*titles));
	char **artists = artists_out ? calloc((size_t)n, sizeof(*artists)) : NULL;
	if (!paths || !titles || (artists_out && !artists)) {
		free(paths);
		free(titles);
		free(artists);
		for (int i = 0; i < n; i++) {
			free(entries[i].name);
		}
		free(entries);
		return 0;
	}
	for (int i = 0; i < n; i++) {
		char full[1024];
		snprintf(full, sizeof(full), "%s/%s", path, entries[i].name);
		paths[i] = strdup(full);
		char title[256], artist[256];
		if (library_track_names(full, title, sizeof(title), artist, sizeof(artist)) && title[0]) {
			titles[i] = strdup(title);
			if (artists && artist[0]) {
				artists[i] = strdup(artist);
			}
		} else {
			titles[i] = title_from_name(entries[i].name);
		}
		free(entries[i].name);
	}
	free(entries);

	*paths_out = paths;
	*titles_out = titles;
	if (artists_out) {
		*artists_out = artists;
	}
	return n;
}

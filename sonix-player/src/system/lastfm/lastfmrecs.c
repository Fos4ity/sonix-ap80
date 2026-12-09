#define _GNU_SOURCE 1
#include "lastfmrecs.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "src/system/core/config.h"
#include "src/system/core/json.h"
#include "src/system/device/sonixpkg.h"
#include "src/system/lastfm/lastfm.h"
#include "src/system/net/http.h"
#include "src/system/net/wifi.h"

#ifndef LASTFM_READ_API
#define LASTFM_READ_API "https://ws.audioscrobbler.com/2.0/"
#endif
#define AGENT "User-Agent: Sonix/" SONIXPKG_VERSION " ( https://github.com/Fos4ity/sonix-ap80 )\r\n"
#define TIMEOUT_SECS 15
#define BODY_LIMIT (512 * 1024)

// The account's artists of the last three months the neighbours are looked
// for, and how many neighbours of each are asked for.
#define SEEDS_MAX 8
#define SIMILAR_PER_SEED 30
// The artists the account has played at all, left out of the list.
#define KNOWN_MAX 300
#define CANDIDATES_MAX (SEEDS_MAX * SIMILAR_PER_SEED)
// How long the account's list is served again before it is built anew.
#define CACHE_SECS (6 * 3600)
#define CACHE_VERSION "lastfmrecs1"

// Last.fm's placeholder for a missing picture: the grey star.
#define PLACEHOLDER_HASH "2a96cbd8b46e442fc41c2b86b821562f"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static bool started;
static bool request_waiting;
static bool request_force;
static char request_seed[128];
static bool working;

static lastfm_rec_t recs[LASTFMRECS_MAX];
static int rec_count;
static lastfmrecs_state_t state = LASTFMRECS_IDLE;
static char why_text[160];
static char current_seed[128];
static unsigned serial;
// Moves with each request: a build that has been asked again stops writing.
static unsigned generation;
static unsigned build_generation; // worker only

// The account's list as last built, for serving again.
static lastfm_rec_t kept[LASTFMRECS_MAX];
static int kept_count;
static long long kept_when;
static char kept_user[128];
static bool kept_loaded;

static void bump_locked(void) { serial++; }

static bool stale(void) {
	pthread_mutex_lock(&lock);
	bool gone = generation != build_generation;
	pthread_mutex_unlock(&lock);
	return gone;
}

// ---------------------------------------------------------------------------
// requests
// ---------------------------------------------------------------------------

typedef struct {
	char key[64];
	char user[128];
} account_t;

static void append_param(char *url, size_t size, const char *name, const char *value) {
	size_t len = strlen(url);
	char encoded[600];
	http_url_encode(value, encoded, sizeof(encoded));
	snprintf(url + len, size - len, "&%s=%s", name, encoded);
}

// One reading call. NULL-terminated name/value pairs follow `method`. On
// success the parsed document is in *doc and the body, which it points into,
// in *body; free both. Last.fm's own message goes to `why` on failure.
static bool api_get(const account_t *acc, json_doc_t *doc, char **body, char *why, size_t why_size,
					const char *method, ...) {
	char url[2048];
	snprintf(url, sizeof(url), "%s?method=%s&format=json", LASTFM_READ_API, method);
	append_param(url, sizeof(url), "api_key", acc->key);
	va_list ap;
	va_start(ap, method);
	for (;;) {
		const char *name = va_arg(ap, const char *);
		if (!name) {
			break;
		}
		const char *value = va_arg(ap, const char *);
		append_param(url, sizeof(url), name, value ? value : "");
	}
	va_end(ap);

	*body = NULL;
	int status = 0;
	if (!http_get_ex(url, AGENT, true, body, NULL, BODY_LIMIT, TIMEOUT_SECS, &status) || !*body) {
		const char *err = http_last_error();
		snprintf(why, why_size, "%s", err && err[0] ? err : "no answer");
		free(*body);
		*body = NULL;
		return false;
	}
	if (!json_parse(*body, doc)) {
		snprintf(why, why_size, "HTTP %d", status);
		free(*body);
		*body = NULL;
		return false;
	}
	int root = json_root(doc);
	int err = json_get(doc, root, "error");
	if (err >= 0) {
		if (!json_obj_str(doc, root, "message", why, why_size)) {
			snprintf(why, why_size, "error %ld", json_long(doc, err, 0));
		}
		json_free(doc);
		free(*body);
		*body = NULL;
		return false;
	}
	return true;
}

// A number Last.fm writes as a string ("96336"), or as a number.
static long number_field(const json_doc_t *doc, int obj, const char *key) {
	int tok = json_get(doc, obj, key);
	if (tok < 0) {
		return 0;
	}
	if (doc->toks[tok].type == JSON_STRING) {
		char text[32] = "";
		json_str(doc, tok, text, sizeof(text));
		return atol(text);
	}
	return json_long(doc, tok, 0);
}

static double float_field(const json_doc_t *doc, int obj, const char *key) {
	int tok = json_get(doc, obj, key);
	if (tok < 0) {
		return 0;
	}
	if (doc->toks[tok].type == JSON_STRING) {
		char text[32] = "";
		json_str(doc, tok, text, sizeof(text));
		return atof(text);
	}
	return json_double(doc, tok, 0);
}

// The largest real picture in an "image" array.
static void pick_image(const json_doc_t *doc, int obj, char *out, size_t size) {
	out[0] = '\0';
	int images = json_get(doc, obj, "image");
	int n = json_len(doc, images);
	static const char *const ORDER[] = {"mega", "extralarge", "large", "medium"};
	for (size_t o = 0; o < sizeof(ORDER) / sizeof(ORDER[0]) && !out[0]; o++) {
		for (int i = 0; i < n; i++) {
			int img = json_at(doc, images, i);
			char kind[16] = "", url[512] = "";
			json_obj_str(doc, img, "size", kind, sizeof(kind));
			json_obj_str(doc, img, "#text", url, sizeof(url));
			if (strcmp(kind, ORDER[o]) == 0 && url[0] && !strstr(url, PLACEHOLDER_HASH)) {
				snprintf(out, size, "%s", url);
				break;
			}
		}
	}
}

// ---------------------------------------------------------------------------
// building the list
// ---------------------------------------------------------------------------

typedef struct {
	char name[128];
	double score;
	int seeds;
	char similar_to[LASTFMRECS_SIMILAR_MAX][128];
	int similar_count;
} candidate_t;

static bool name_in(const char (*names)[128], int count, const char *name) {
	for (int i = 0; i < count; i++) {
		if (strcasecmp(names[i], name) == 0) {
			return true;
		}
	}
	return false;
}

static int candidate_cmp(const void *a, const void *b) {
	const candidate_t *x = a, *y = b;
	// Close to several of the account's artists beats very close to one.
	if (x->score != y->score) {
		return x->score < y->score ? 1 : -1;
	}
	return strcasecmp(x->name, y->name);
}

// The account's top artists over `period`, into names.
static int top_artists(const account_t *acc, const char *period, int limit, char (*names)[128], char *why,
					   size_t why_size, bool *failed) {
	json_doc_t doc;
	char *body;
	char limit_text[16];
	snprintf(limit_text, sizeof(limit_text), "%d", limit);
	if (!api_get(acc, &doc, &body, why, why_size, "user.gettopartists", "user", acc->user, "period", period,
				 "limit", limit_text, NULL)) {
		*failed = true;
		return 0;
	}
	int list = json_path(&doc, json_root(&doc), "topartists.artist");
	int n = json_len(&doc, list);
	int count = 0;
	for (int i = 0; i < n && count < limit; i++) {
		if (json_obj_str(&doc, json_at(&doc, list, i), "name", names[count], 128) && names[count][0]) {
			count++;
		}
	}
	json_free(&doc);
	free(body);
	return count;
}

// The artist's most played track, its listeners and length, and the cover of
// the first of its most played albums that has one.
static void fill_details(const account_t *acc, lastfm_rec_t *rec) {
	json_doc_t doc;
	char *body;
	char why[160];
	if (api_get(acc, &doc, &body, why, sizeof(why), "artist.gettoptracks", "artist", rec->artist, "limit", "1",
				"autocorrect", "1", NULL)) {
		int track = json_path(&doc, json_root(&doc), "toptracks.track.0");
		if (track >= 0) {
			json_obj_str(&doc, track, "name", rec->track, sizeof(rec->track));
			rec->listeners = number_field(&doc, track, "listeners");
		}
		json_free(&doc);
		free(body);
	}
	if (rec->track[0] && api_get(acc, &doc, &body, why, sizeof(why), "track.getinfo", "artist", rec->artist,
								 "track", rec->track, "autocorrect", "1", NULL)) {
		int track = json_get(&doc, json_root(&doc), "track");
		long ms = number_field(&doc, track, "duration");
		rec->duration = (int)(ms / 1000);
		if (!rec->listeners) {
			rec->listeners = number_field(&doc, track, "listeners");
		}
		json_free(&doc);
		free(body);
	}
	if (api_get(acc, &doc, &body, why, sizeof(why), "artist.gettopalbums", "artist", rec->artist, "limit", "5",
				"autocorrect", "1", NULL)) {
		int list = json_path(&doc, json_root(&doc), "topalbums.album");
		int n = json_len(&doc, list);
		for (int i = 0; i < n && !rec->image[0]; i++) {
			int album = json_at(&doc, list, i);
			char name[192] = "";
			json_obj_str(&doc, album, "name", name, sizeof(name));
			if (!name[0] || strcmp(name, "(null)") == 0) {
				continue;
			}
			pick_image(&doc, album, rec->image, sizeof(rec->image));
			if (rec->image[0]) {
				snprintf(rec->album, sizeof(rec->album), "%s", name);
			}
		}
		json_free(&doc);
		free(body);
	}
}

// Fills in the list one card at a time, so the page shows them as they come.
static void publish_detailed(const account_t *acc, const lastfm_rec_t *list, int count) {
	for (int i = 0; i < count && !stale(); i++) {
		lastfm_rec_t rec = list[i];
		fill_details(acc, &rec);
		pthread_mutex_lock(&lock);
		if (i < LASTFMRECS_MAX && generation == build_generation) {
			recs[i] = rec;
			rec_count = i + 1;
			bump_locked();
		}
		pthread_mutex_unlock(&lock);
	}
}

static void finish(lastfmrecs_state_t final, const char *why) {
	pthread_mutex_lock(&lock);
	if (generation != build_generation) {
		pthread_mutex_unlock(&lock);
		return;
	}
	state = final;
	snprintf(why_text, sizeof(why_text), "%s", why ? why : "");
	bump_locked();
	pthread_mutex_unlock(&lock);
}

// ---------------------------------------------------------------------------
// the kept list, beside the configuration
// ---------------------------------------------------------------------------

static void cache_path(char *out, size_t size) {
	const char *cfg = config_path();
	const char *slash = cfg ? strrchr(cfg, '/') : NULL;
	if (slash && slash != cfg) {
		snprintf(out, size, "%.*s/lastfm_recs.txt", (int)(slash - cfg), cfg);
	} else {
		snprintf(out, size, "/tmp/lastfm_recs.txt");
	}
}

static void clean_field(char *s) {
	for (; *s; s++) {
		if (*s == '\t' || *s == '\n' || *s == '\r') {
			*s = ' ';
		}
	}
}

static void cache_save(void) {
	char path[512], tmp[520];
	cache_path(path, sizeof(path));
	snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	FILE *f = fopen(tmp, "w");
	if (!f) {
		return;
	}
	char user[128];
	snprintf(user, sizeof(user), "%s", kept_user);
	clean_field(user);
	fprintf(f, "%s\t%lld\t%s\n", CACHE_VERSION, kept_when, user);
	for (int i = 0; i < kept_count; i++) {
		lastfm_rec_t r = kept[i];
		clean_field(r.artist);
		clean_field(r.track);
		clean_field(r.album);
		clean_field(r.image);
		fprintf(f, "%s\t%s\t%s\t%s\t%ld\t%d", r.artist, r.track, r.album, r.image, r.listeners, r.duration);
		for (int s = 0; s < r.similar_count; s++) {
			clean_field(r.similar_to[s]);
			fprintf(f, "\t%s", r.similar_to[s]);
		}
		fputc('\n', f);
	}
	bool ok = fflush(f) == 0;
	ok = fclose(f) == 0 && ok;
	if (ok) {
		rename(tmp, path);
	} else {
		remove(tmp);
	}
}

// The next tab-separated field of *line, cut in place.
static char *next_field(char **line) {
	if (!*line) {
		return NULL;
	}
	char *start = *line;
	char *tab = strchr(start, '\t');
	if (tab) {
		*tab = '\0';
		*line = tab + 1;
	} else {
		*line = NULL;
	}
	return start;
}

static void cache_load(void) {
	kept_loaded = true;
	char path[512];
	cache_path(path, sizeof(path));
	FILE *f = fopen(path, "r");
	if (!f) {
		return;
	}
	char line[2048];
	if (fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = '\0';
		char *p = line;
		char *version = next_field(&p);
		char *when = next_field(&p);
		char *user = next_field(&p);
		if (version && strcmp(version, CACHE_VERSION) == 0 && when && user) {
			kept_when = atoll(when);
			snprintf(kept_user, sizeof(kept_user), "%s", user);
			while (kept_count < LASTFMRECS_MAX && fgets(line, sizeof(line), f)) {
				line[strcspn(line, "\r\n")] = '\0';
				p = line;
				lastfm_rec_t *r = &kept[kept_count];
				memset(r, 0, sizeof(*r));
				char *fields[6];
				bool whole = true;
				for (int i = 0; i < 6; i++) {
					fields[i] = next_field(&p);
					whole = whole && fields[i];
				}
				if (!whole || !fields[0][0]) {
					continue;
				}
				snprintf(r->artist, sizeof(r->artist), "%s", fields[0]);
				snprintf(r->track, sizeof(r->track), "%s", fields[1]);
				snprintf(r->album, sizeof(r->album), "%s", fields[2]);
				snprintf(r->image, sizeof(r->image), "%s", fields[3]);
				r->listeners = atol(fields[4]);
				r->duration = atoi(fields[5]);
				char *s;
				while (r->similar_count < LASTFMRECS_SIMILAR_MAX && (s = next_field(&p))) {
					snprintf(r->similar_to[r->similar_count++], 128, "%s", s);
				}
				kept_count++;
			}
		}
	}
	fclose(f);
}

// ---------------------------------------------------------------------------
// the worker
// ---------------------------------------------------------------------------

static void build(const char *seed_artist, bool force) {
	account_t acc;
	if (!lastfm_read_account(acc.key, sizeof(acc.key), acc.user, sizeof(acc.user))) {
		finish(LASTFMRECS_NO_ACCOUNT, NULL);
		return;
	}
	bool personal = !seed_artist[0];

	if (personal) {
		if (!kept_loaded) {
			cache_load();
		}
		long long now = (long long)time(NULL);
		if (!force && kept_count > 0 && strcmp(kept_user, acc.user) == 0 && now >= kept_when &&
			now - kept_when < CACHE_SECS) {
			pthread_mutex_lock(&lock);
			if (generation == build_generation) {
				memcpy(recs, kept, sizeof(kept[0]) * (size_t)kept_count);
				rec_count = kept_count;
			}
			pthread_mutex_unlock(&lock);
			finish(LASTFMRECS_READY, NULL);
			return;
		}
	}

#ifndef HOST_BUILD // the simulator goes out through the computer's network
	wifi_status_t wifi;
	wifi_get_status(&wifi);
	if (wifi.state != WIFI_STATE_CONNECTED) {
		finish(LASTFMRECS_FAILED, "Wi-Fi");
		return;
	}
#endif

	static char seeds[SEEDS_MAX][128];
	static char known[KNOWN_MAX][128];
	int seed_count = 0, known_count = 0;
	char why[160] = "";
	bool failed = false;

	if (personal) {
		seed_count = top_artists(&acc, "3month", SEEDS_MAX, seeds, why, sizeof(why), &failed);
		if (!failed && seed_count == 0) {
			seed_count = top_artists(&acc, "overall", SEEDS_MAX, seeds, why, sizeof(why), &failed);
		}
		if (failed) {
			finish(LASTFMRECS_FAILED, why);
			return;
		}
		if (seed_count == 0) {
			finish(LASTFMRECS_NO_HISTORY, NULL);
			return;
		}
		bool ignored = false;
		known_count = top_artists(&acc, "overall", KNOWN_MAX, known, why, sizeof(why), &ignored);
	} else {
		snprintf(seeds[0], sizeof(seeds[0]), "%s", seed_artist);
		seed_count = 1;
	}

	static candidate_t cands[CANDIDATES_MAX];
	int cand_count = 0;
	bool any_answer = false;
	char limit_text[16];
	snprintf(limit_text, sizeof(limit_text), "%d", SIMILAR_PER_SEED);
	for (int s = 0; s < seed_count && !stale(); s++) {
		json_doc_t doc;
		char *body;
		if (!api_get(&acc, &doc, &body, why, sizeof(why), "artist.getsimilar", "artist", seeds[s], "limit",
					 limit_text, "autocorrect", "1", NULL)) {
			continue;
		}
		any_answer = true;
		int list = json_path(&doc, json_root(&doc), "similarartists.artist");
		int n = json_len(&doc, list);
		for (int i = 0; i < n; i++) {
			int a = json_at(&doc, list, i);
			char name[128] = "";
			if (!json_obj_str(&doc, a, "name", name, sizeof(name)) || !name[0]) {
				continue;
			}
			if (name_in((const char (*)[128])seeds, seed_count, name) ||
				name_in((const char (*)[128])known, known_count, name)) {
				continue;
			}
			double match = float_field(&doc, a, "match");
			candidate_t *c = NULL;
			for (int k = 0; k < cand_count && !c; k++) {
				if (strcasecmp(cands[k].name, name) == 0) {
					c = &cands[k];
				}
			}
			if (!c) {
				if (cand_count >= CANDIDATES_MAX) {
					continue;
				}
				c = &cands[cand_count++];
				memset(c, 0, sizeof(*c));
				snprintf(c->name, sizeof(c->name), "%s", name);
			}
			c->score += match;
			c->seeds++;
			if (c->similar_count < LASTFMRECS_SIMILAR_MAX) {
				snprintf(c->similar_to[c->similar_count++], 128, "%s", seeds[s]);
			}
		}
		json_free(&doc);
		free(body);
	}
	if (!any_answer) {
		finish(LASTFMRECS_FAILED, why);
		return;
	}
	qsort(cands, (size_t)cand_count, sizeof(cands[0]), candidate_cmp);

	int count = cand_count < LASTFMRECS_MAX ? cand_count : LASTFMRECS_MAX;
	static lastfm_rec_t list[LASTFMRECS_MAX];
	for (int i = 0; i < count; i++) {
		memset(&list[i], 0, sizeof(list[i]));
		snprintf(list[i].artist, sizeof(list[i].artist), "%s", cands[i].name);
		list[i].similar_count = cands[i].similar_count;
		memcpy(list[i].similar_to, cands[i].similar_to, sizeof(list[i].similar_to));
	}
	publish_detailed(&acc, list, count);

	if (personal && count > 0 && !stale()) {
		pthread_mutex_lock(&lock);
		memcpy(kept, recs, sizeof(recs[0]) * (size_t)rec_count);
		kept_count = rec_count;
		pthread_mutex_unlock(&lock);
		kept_when = (long long)time(NULL);
		snprintf(kept_user, sizeof(kept_user), "%s", acc.user);
		cache_save();
	}
	finish(LASTFMRECS_READY, NULL);
}

static void *worker_main(void *arg) {
	(void)arg;
	for (;;) {
		pthread_mutex_lock(&lock);
		while (!request_waiting) {
			working = false;
			pthread_cond_wait(&wake, &lock);
		}
		working = true;
		request_waiting = false;
		char seed[128];
		snprintf(seed, sizeof(seed), "%s", request_seed);
		bool force = request_force;
		build_generation = generation;
		pthread_mutex_unlock(&lock);

		build(seed, force);
	}
	return NULL;
}

void lastfmrecs_request(const char *seed_artist, bool force) {
	pthread_mutex_lock(&lock);
	if (!started) {
		pthread_t thread;
		if (pthread_create(&thread, NULL, worker_main, NULL) != 0) {
			pthread_mutex_unlock(&lock);
			return;
		}
		pthread_detach(thread);
		started = true;
	}
	snprintf(request_seed, sizeof(request_seed), "%s", seed_artist ? seed_artist : "");
	snprintf(current_seed, sizeof(current_seed), "%s", request_seed);
	request_force = force;
	request_waiting = true;
	generation++;
	rec_count = 0;
	state = LASTFMRECS_LOADING;
	why_text[0] = '\0';
	bump_locked();
	pthread_cond_signal(&wake);
	pthread_mutex_unlock(&lock);
}

unsigned lastfmrecs_serial(void) {
	pthread_mutex_lock(&lock);
	unsigned s = serial;
	pthread_mutex_unlock(&lock);
	return s;
}

bool lastfmrecs_busy(void) {
	pthread_mutex_lock(&lock);
	bool busy = working || request_waiting;
	pthread_mutex_unlock(&lock);
	return busy;
}

int lastfmrecs_get(lastfm_rec_t *out, int max, lastfmrecs_state_t *state_out, char *why, size_t why_size,
				   char *seed_out, size_t seed_size) {
	pthread_mutex_lock(&lock);
	int n = rec_count < max ? rec_count : max;
	if (n > 0) {
		memcpy(out, recs, sizeof(recs[0]) * (size_t)n);
	}
	if (state_out) {
		*state_out = state;
	}
	if (why) {
		snprintf(why, why_size, "%s", why_text);
	}
	if (seed_out) {
		snprintf(seed_out, seed_size, "%s", current_seed);
	}
	pthread_mutex_unlock(&lock);
	return n;
}

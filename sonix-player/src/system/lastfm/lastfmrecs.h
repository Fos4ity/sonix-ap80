#ifndef LASTFMRECS_H
#define LASTFMRECS_H

#include <stdbool.h>
#include <stddef.h>

// Recommendations from Last.fm: artists similar to the ones the signed-in
// account plays most, or to one artist (what is playing), each with its best
// known track, that track's listener count and the cover of its best known
// album.
//
// Last.fm has no recommendation call in its public API any more, so the list
// is put together here: the account's top artists of the last three months
// are the seeds, artist.getSimilar gives the neighbours of each, an artist
// near several seeds ranks higher, and the artists the account already plays
// are left out. Last.fm stopped serving artist photos in 2019 (every one is
// the same grey star), so the picture is the cover of the artist's most played
// album, which it still serves.
//
// Everything runs on a thread of its own; the page asks and polls the serial.
// Only reading calls are made, with the API key alone: nothing is signed and
// nothing is written to the account.

#define LASTFMRECS_MAX 12
#define LASTFMRECS_SIMILAR_MAX 3

typedef struct {
	char artist[128];
	char track[192];  // the artist's most played track, "" when unknown
	char album[192];  // the album the image belongs to
	char image[512];  // URL of the album cover, "" when there is none
	long listeners;	  // of the track (of the artist when the track is unknown)
	int duration;	  // of the track in seconds, 0 when unknown
	int similar_count;
	char similar_to[LASTFMRECS_SIMILAR_MAX][128]; // the seeds it is close to
} lastfm_rec_t;

typedef enum {
	LASTFMRECS_IDLE,
	LASTFMRECS_LOADING,
	LASTFMRECS_READY,
	LASTFMRECS_NO_ACCOUNT, // no keys or not signed in
	LASTFMRECS_NO_HISTORY, // the account has no plays to start from
	LASTFMRECS_FAILED,	   // `why` says what went wrong
} lastfmrecs_state_t;

// Starts building the list. `seed_artist` NULL or "" = from the account's
// listening; otherwise artists similar to that one. The account's list is kept
// for a few hours (and across restarts, beside the configuration) and served
// again unless `force`.
void lastfmrecs_request(const char *seed_artist, bool force);

// A list is being built: the Wi-Fi is wanted.
bool lastfmrecs_busy(void);

// Moves whenever the list or the state changes.
unsigned lastfmrecs_serial(void);

// A copy of the list as it is now: cards fill in one by one while loading.
// Returns how many were written into `out`.
int lastfmrecs_get(lastfm_rec_t *out, int max, lastfmrecs_state_t *state, char *why, size_t why_size,
				   char *seed_out, size_t seed_size);

#endif /* LASTFMRECS_H */

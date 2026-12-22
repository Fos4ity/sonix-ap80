#ifndef FOLDERPLAYLISTS_H
#define FOLDERPLAYLISTS_H

#include <stdbool.h>

// Playlists that are folders on the card.
//
// One folder on the card holds them: every folder inside it is a playlist,
// named after the folder, holding the audio files directly in it, in the
// order of their file names (numbers by value, so "2 ..." before "10 ...").
// A playlist mixes records, so the names are what say its order. Nothing is
// copied into the index: what the folder holds when the playlist is opened is
// the playlist, so a file added to or taken out of the folder on a computer is
// in or out of the playlist at once, and the device never edits the folder.
//
// Which folder holds them: [music] playlist_folder in the configuration -- a
// path on the card such as "Playlists" or "Music/Playlists", or an absolute
// one -- and otherwise the first of these at the top of the card that exists,
// whatever their case: Playlists, Music/Playlists, Playlist. The last is also
// where the M3U backups live; those are files, and only folders count here.

#define FOLDERPLAYLISTS_NAME_MAX 200

typedef struct {
	char name[FOLDERPLAYLISTS_NAME_MAX + 1]; // the folder's own name
	char path[512];							 // the folder
	int tracks;								 // playable files directly in it
} folderplaylist_t;

// The folder that holds them, in `out`. False when there is none on the card.
bool folderplaylists_root(char *out, unsigned out_size);

// Fills `out` with at most `max` folder playlists, sorted by name (naturally);
// folders with nothing playable in them are left out. Returns how many were written. Reads
// the card: one directory listing per folder.
int folderplaylists_list(folderplaylist_t *out, int max);

// The tracks of the folder playlist at `path`, in order. `paths_out` and
// `titles_out` receive arrays the caller frees with folderplaylists_free();
// `artists_out` may be NULL, and an artist may be NULL where none is known.
// Titles and artists come from the index, else the file name. Returns how many
// tracks, 0 when there are none or the folder cannot be read.
int folderplaylists_load(const char *path, char ***paths_out, char ***titles_out, char ***artists_out);
void folderplaylists_free(char **list, int count);

#endif // FOLDERPLAYLISTS_H

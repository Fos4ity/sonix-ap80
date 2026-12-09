#ifndef LASTFMRECSPAGE_H
#define LASTFMRECSPAGE_H

#include <stdbool.h>

#include "src/gui/shell/gui.h"

#include "lvgl/lvgl.h"

// The Last.fm recommendations page: one big card per artist, with the cover
// of their best known album, their best known track, its listeners and the
// artists of yours they are similar to. A tap plays the track on YouTube
// Music, followed by its mix.
void lastfmrecspage_init(gui_config_t *cfg);

// Opens the page: from the account's listening, or `like_playing` = artists
// similar to the one playing now.
void lastfmrecspage_open(bool like_playing);

lv_obj_t *lastfmrecspage_screen(void);

#endif /* LASTFMRECSPAGE_H */

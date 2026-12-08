#ifndef PLAYERSTYLEPAGE_H
#define PLAYERSTYLEPAGE_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *playerstylepage_screen;

void playerstylepage_init(gui_config_t *cfg);
// Every choice of the page back to what a new player starts with.
void playerstylepage_reset_defaults(void);

#endif // PLAYERSTYLEPAGE_H

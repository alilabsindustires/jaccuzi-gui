#ifndef UI_MAINSCREEN_H
#define UI_MAINSCREEN_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_mainScreen;

void ui_mainScreen_screen_init(void);
void ui_mainScreen_screen_destroy(void);
void ui_mainScreen_refresh(void);
void ui_mainScreen_rebuild_icons(void);

#ifdef __cplusplus
}
#endif

#endif

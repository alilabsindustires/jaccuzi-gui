#ifndef UI_SETTINGSSCREEN_H
#define UI_SETTINGSSCREEN_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_settingsScreen;

void ui_settingsScreen_screen_init(void);
void ui_settingsScreen_refresh(void);

#ifdef __cplusplus
}
#endif

#endif

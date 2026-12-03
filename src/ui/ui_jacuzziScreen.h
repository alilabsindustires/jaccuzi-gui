#ifndef UI_JACUZZISCREEN_H
#define UI_JACUZZISCREEN_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_jacuzziScreen;

void ui_jacuzziScreen_screen_init(void);
void ui_jacuzziScreen_refresh(void);

#ifdef __cplusplus
}
#endif

#endif

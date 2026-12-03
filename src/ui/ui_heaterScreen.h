#ifndef UI_HEATERSCREEN_H
#define UI_HEATERSCREEN_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_heaterScreen;

void ui_heaterScreen_screen_init(void);
void ui_heaterScreen_refresh(void);

#ifdef __cplusplus
}
#endif

#endif

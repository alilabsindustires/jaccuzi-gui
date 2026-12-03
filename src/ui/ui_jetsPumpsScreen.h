#ifndef UI_JETSPUMPSSCREEN_H
#define UI_JETSPUMPSSCREEN_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_jetsPumpsScreen;

void ui_jetsPumpsScreen_screen_init(void);
void ui_jetsPumpsScreen_refresh(void);

#ifdef __cplusplus
}
#endif

#endif

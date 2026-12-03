#ifndef UI_POOLSCREEN_H
#define UI_POOLSCREEN_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_poolScreen;

void ui_poolScreen_screen_init(void);
void ui_poolScreen_refresh(void);

#ifdef __cplusplus
}
#endif

#endif

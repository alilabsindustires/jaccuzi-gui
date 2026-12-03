#ifndef UI_LIGHTINGSCREEN_H
#define UI_LIGHTINGSCREEN_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_lightingScreen;

void ui_lightingScreen_screen_init(void);
void ui_lightingScreen_refresh(void);

#ifdef __cplusplus
}
#endif

#endif

#ifndef UI_SANITIZESCREEN_H
#define UI_SANITIZESCREEN_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_sanitizeScreen;

void ui_sanitizeScreen_screen_init(void);
void ui_sanitizeScreen_refresh(void);

#ifdef __cplusplus
}
#endif

#endif

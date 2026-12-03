#ifndef UI_WELLCOMESCREEN_H
#define UI_WELLCOMESCREEN_H

#include "lvgl.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern lv_obj_t * ui_wellcomeScreen;
extern lv_obj_t * ui_wellcomeScreenLoadingBar;
extern lv_obj_t * ui_wellcomeScreenLoadinTextLabel;

void ui_wellcomeScreen_screen_init(void);
void ui_wellcomeScreen_screen_destroy(void);
void ui_wellcomeScreen_set_progress(int32_t pct, uint32_t elapsed_ms);

#ifdef __cplusplus
}
#endif

#endif

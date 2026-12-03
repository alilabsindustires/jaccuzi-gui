#ifndef _JACCUZI_GUI_UI_H
#define _JACCUZI_GUI_UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"
#include "ui_wellcomeScreen.h"
#include "ui_mainScreen.h"
#include "ui_jacuzziScreen.h"
#include "ui_poolScreen.h"
#include "ui_sanitizeScreen.h"
#include "ui_lightingScreen.h"
#include "ui_heaterScreen.h"
#include "ui_jetsPumpsScreen.h"
#include "ui_settingsScreen.h"

void ui_init(void);
void ui_destroy(void);

void ui_update_boot_progress(int32_t pct, uint32_t elapsed_ms);
void ui_enter_main_screen(void);

void ui_open_main_screen(void);
void ui_open_jacuzzi_screen(void);
void ui_open_pool_screen(void);
void ui_open_sanitize_screen(void);
void ui_open_lighting_screen(void);
void ui_open_heater_screen(void);
void ui_open_jets_pumps_screen(void);
void ui_open_settings_screen(void);

#ifdef __cplusplus
}
#endif

#endif

#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"

static lv_timer_t * s_uiRefreshTimer = NULL;

static void ui_periodic_refresh_cb(lv_timer_t *t) {
    lv_obj_t *act = lv_scr_act();
    if (act == ui_mainScreen) {
        ui_mainScreen_refresh();
    } else if (act == ui_jacuzziScreen) {
        ui_jacuzziScreen_refresh();
    } else if (act == ui_poolScreen) {
        ui_poolScreen_refresh();
    } else if (act == ui_sanitizeScreen) {
        ui_sanitizeScreen_refresh();
    } else if (act == ui_lightingScreen) {
        ui_lightingScreen_refresh();
    } else if (act == ui_heaterScreen) {
        ui_heaterScreen_refresh();
    } else if (act == ui_jetsPumpsScreen) {
        ui_jetsPumpsScreen_refresh();
    } else if (act == ui_settingsScreen) {
        ui_settingsScreen_refresh();
    }
}

void ui_init(void) {
    lv_disp_t *dispp = lv_disp_get_default();
    lv_theme_t *theme = lv_theme_default_init(dispp, UI_COL_CYAN, UI_COL_AMBER, true, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);

    ui_wellcomeScreen_screen_init();
    ui_mainScreen_screen_init();

    lv_disp_load_scr(ui_wellcomeScreen);

    if (!s_uiRefreshTimer) {
        s_uiRefreshTimer = lv_timer_create(ui_periodic_refresh_cb, 250, NULL);
    }
}

void ui_update_boot_progress(int32_t pct, uint32_t elapsed_ms) {
    ui_wellcomeScreen_set_progress(pct, elapsed_ms);
}

void ui_enter_main_screen(void) {
    ui_mainScreen_rebuild_icons();
    ui_mainScreen_refresh();
    lv_scr_load_anim(ui_mainScreen, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, true);
    ui_wellcomeScreen = NULL;
    ui_wellcomeScreenLoadingBar = NULL;
    ui_wellcomeScreenLoadinTextLabel = NULL;
}

void ui_open_main_screen(void) {
    ui_mainScreen_rebuild_icons();
    ui_mainScreen_refresh();
    lv_scr_load_anim(ui_mainScreen, LV_SCR_LOAD_ANIM_FADE_ON, 180, 0, false);
}

void ui_open_jacuzzi_screen(void) {
    if (!ui_jacuzziScreen) ui_jacuzziScreen_screen_init();
    ui_jacuzziScreen_refresh();
    lv_scr_load_anim(ui_jacuzziScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0, false);
}

void ui_open_pool_screen(void) {
    if (!ui_poolScreen) ui_poolScreen_screen_init();
    ui_poolScreen_refresh();
    lv_scr_load_anim(ui_poolScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0, false);
}

void ui_open_sanitize_screen(void) {
    if (!ui_sanitizeScreen) ui_sanitizeScreen_screen_init();
    ui_sanitizeScreen_refresh();
    lv_scr_load_anim(ui_sanitizeScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0, false);
}

void ui_open_lighting_screen(void) {
    if (!ui_lightingScreen) ui_lightingScreen_screen_init();
    ui_lightingScreen_refresh();
    lv_scr_load_anim(ui_lightingScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0, false);
}

void ui_open_heater_screen(void) {
    if (!ui_heaterScreen) ui_heaterScreen_screen_init();
    ui_heaterScreen_refresh();
    lv_scr_load_anim(ui_heaterScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0, false);
}

void ui_open_jets_pumps_screen(void) {
    if (!ui_jetsPumpsScreen) ui_jetsPumpsScreen_screen_init();
    ui_jetsPumpsScreen_refresh();
    lv_scr_load_anim(ui_jetsPumpsScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0, false);
}

void ui_open_settings_screen(void) {
    if (!ui_settingsScreen) ui_settingsScreen_screen_init();
    ui_settingsScreen_refresh();
    lv_scr_load_anim(ui_settingsScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0, false);
}

void ui_destroy(void) {
    if (s_uiRefreshTimer) {
        lv_timer_del(s_uiRefreshTimer);
        s_uiRefreshTimer = NULL;
    }
    ui_wellcomeScreen_screen_destroy();
    ui_mainScreen_screen_destroy();
}

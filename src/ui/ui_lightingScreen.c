#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_lightingScreen = NULL;

static lv_obj_t * s_wifiLbl   = NULL;
static lv_obj_t * s_timeLbl   = NULL;
static lv_obj_t * s_cw        = NULL;
static lv_obj_t * s_masterSw  = NULL;
static lv_obj_t * s_briSld    = NULL;
static lv_obj_t * s_briLbl    = NULL;
static lv_obj_t * s_modeDd    = NULL;

static void on_back(lv_event_t *e) {
    ui_open_main_screen();
}

static void on_master_changed(lv_event_t *e) {
    g_runtime.lightsOn = lv_obj_has_state(s_masterSw, LV_STATE_CHECKED);
}

static void on_bri_changed(lv_event_t *e) {
    g_runtime.lightsBrightness = (uint8_t)lv_slider_get_value(s_briSld);
    g_runtime.lightsOn = (g_runtime.lightsBrightness > 0);
    ui_lightingScreen_refresh();
}

static void on_color_changed(lv_event_t *e) {
    lv_color_t c = lv_colorwheel_get_rgb(s_cw);
    g_runtime.lightsColorHex = lv_color_to32(c) & 0x00FFFFFF;
}

static void on_mode_changed(lv_event_t *e) {
    g_runtime.lightsMode = (uint8_t)lv_dropdown_get_selected(s_modeDd);
}

void ui_lightingScreen_screen_init(void) {
    ui_lightingScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_lightingScreen);

    ui_create_sub_topbar(ui_lightingScreen, "LIGHTING", true, on_back,
                         NULL, &s_timeLbl, &s_wifiLbl);

    // Left: RGB Color Wheel
    s_cw = lv_colorwheel_create(ui_lightingScreen, true);
    lv_obj_set_size(s_cw, 138, 138);
    lv_obj_set_pos(s_cw, 12, 56);
    lv_colorwheel_set_rgb(s_cw, lv_color_hex(g_runtime.lightsColorHex));
    lv_obj_add_event_cb(s_cw, on_color_changed, LV_EVENT_VALUE_CHANGED, NULL);

    // Right: Master Power, Brightness, and Effect Mode
    lv_obj_t *panel = lv_obj_create(ui_lightingScreen);
    lv_obj_set_size(panel, 152, 196);
    lv_obj_set_pos(panel, 160, 36);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(panel, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(panel, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(panel, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(panel, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_all(panel, 8, LV_PART_MAIN);

    lv_obj_t *plbl = lv_label_create(panel);
    lv_label_set_text(plbl, "Lights");
    lv_obj_set_style_text_font(plbl, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(plbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(plbl, LV_ALIGN_TOP_LEFT, 0, 2);

    s_masterSw = lv_switch_create(panel);
    lv_obj_set_size(s_masterSw, 48, 26);
    lv_obj_align(s_masterSw, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(s_masterSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_masterSw, UI_COL_AMBER, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_masterSw);
    lv_obj_add_event_cb(s_masterSw, on_master_changed, LV_EVENT_VALUE_CHANGED, NULL);

    s_briLbl = lv_label_create(panel);
    lv_label_set_text(s_briLbl, "Brightness: 80%");
    lv_obj_set_style_text_font(s_briLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_briLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(s_briLbl, LV_ALIGN_TOP_LEFT, 0, 44);

    s_briSld = lv_slider_create(panel);
    lv_obj_set_size(s_briSld, 132, 12);
    lv_obj_align(s_briSld, LV_ALIGN_TOP_MID, 0, 68);
    lv_slider_set_range(s_briSld, 0, 100);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_AMBER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_WHITE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_briSld, 4, LV_PART_KNOB);
    ui_make_touch_friendly(s_briSld);
    lv_obj_add_event_cb(s_briSld, on_bri_changed, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *mlbl = lv_label_create(panel);
    lv_label_set_text(mlbl, "Scene Mode");
    lv_obj_set_style_text_font(mlbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(mlbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(mlbl, LV_ALIGN_TOP_LEFT, 0, 102);

    s_modeDd = lv_dropdown_create(panel);
    lv_dropdown_set_options(s_modeDd, "Static\nRainbow\nSpa Relax\nParty");
    lv_obj_set_size(s_modeDd, 134, 38);
    lv_obj_align(s_modeDd, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_set_style_bg_color(s_modeDd, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(s_modeDd, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_modeDd, UI_COL_WHITE, LV_PART_MAIN);
    ui_make_touch_friendly(s_modeDd);
    lv_obj_add_event_cb(s_modeDd, on_mode_changed, LV_EVENT_VALUE_CHANGED, NULL);

    ui_lightingScreen_refresh();
}

void ui_lightingScreen_refresh(void) {
    if (!ui_lightingScreen) return;
    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_timeLbl) {
        char dt[24], b[44];
        hw_get_formatted_datetime(dt, sizeof(dt));
        snprintf(b, sizeof(b), "%s | %.1f%s", dt,
                 app_display_temp(g_runtime.jacuzziCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_timeLbl, b);
    }
    if (s_masterSw) {
        if (g_runtime.lightsOn) lv_obj_add_state(s_masterSw, LV_STATE_CHECKED);
        else                    lv_obj_clear_state(s_masterSw, LV_STATE_CHECKED);
    }
    if (s_briSld) lv_slider_set_value(s_briSld, g_runtime.lightsBrightness, LV_ANIM_OFF);
    if (s_briLbl) lv_label_set_text_fmt(s_briLbl, "Brightness: %u%%", g_runtime.lightsBrightness);
    if (s_modeDd) lv_dropdown_set_selected(s_modeDd, g_runtime.lightsMode);
}

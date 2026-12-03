#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_heaterScreen = NULL;

static lv_obj_t * s_wifiLbl   = NULL;
static lv_obj_t * s_ttLbl     = NULL;
static lv_obj_t * s_jCard     = NULL;
static lv_obj_t * s_jSw       = NULL;
static lv_obj_t * s_jTempLbl  = NULL;
static lv_obj_t * s_pCard     = NULL;
static lv_obj_t * s_pSw       = NULL;
static lv_obj_t * s_pTempLbl  = NULL;

static void on_back(lv_event_t *e) { ui_open_main_screen(); }

static void on_sw(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    if (id == 1) g_runtime.jacuzziHeaterOn = on;
    if (id == 2) g_runtime.poolHeaterOn    = on;
    ui_heaterScreen_refresh();
}

static void on_delta(lv_event_t *e) {
    int code = (int)(intptr_t)lv_event_get_user_data(e);
    if (code == 1 || code == -1) {
        g_runtime.jacuzziTargetTempC += (code > 0 ? 0.5f : -0.5f);
        if (g_runtime.jacuzziTargetTempC < 20.0f) g_runtime.jacuzziTargetTempC = 20.0f;
        if (g_runtime.jacuzziTargetTempC > 42.0f) g_runtime.jacuzziTargetTempC = 42.0f;
    } else {
        g_runtime.poolTargetTempC += (code > 0 ? 0.5f : -0.5f);
        if (g_runtime.poolTargetTempC < 15.0f) g_runtime.poolTargetTempC = 15.0f;
        if (g_runtime.poolTargetTempC > 38.0f) g_runtime.poolTargetTempC = 38.0f;
    }
    ui_heaterScreen_refresh();
}

static lv_obj_t * make_heater_card(lv_obj_t *body, const char *title, int sys_id,
                                   lv_obj_t **out_sw, lv_obj_t **out_lbl) {
    lv_obj_t *card = ui_create_card(body, UI_COL_ORANGE, 88);

    lv_obj_t *t = lv_label_create(card);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(t, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(t, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *sw = lv_switch_create(card);
    lv_obj_set_size(sw, 48, 24);
    lv_obj_align(sw, LV_ALIGN_TOP_RIGHT, 0, -2);
    lv_obj_set_style_bg_color(sw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw, UI_COL_ORANGE, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(sw);
    lv_obj_add_event_cb(sw, on_sw, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)sys_id);
    *out_sw = sw;

    lv_obj_t *bm = lv_btn_create(card);
    lv_obj_set_size(bm, 56, 34);
    lv_obj_align(bm, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_bg_color(bm, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(bm, UI_COL_ORANGE, LV_PART_MAIN);
    lv_obj_set_style_border_width(bm, 1, LV_PART_MAIN);
    ui_make_touch_friendly(bm);
    lv_obj_add_event_cb(bm, on_delta, LV_EVENT_CLICKED, (void *)(intptr_t)(sys_id == 1 ? -1 : -2));
    lv_obj_t *ml = lv_label_create(bm); lv_label_set_text(ml, LV_SYMBOL_MINUS); lv_obj_center(ml);

    lv_obj_t *vl = lv_label_create(card);
    lv_label_set_text(vl, "39.0\xC2\xB0" "C");
    lv_obj_set_style_text_font(vl, &lv_font_montserrat_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(vl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(vl, LV_ALIGN_BOTTOM_MID, 0, -2);
    *out_lbl = vl;

    lv_obj_t *bp = lv_btn_create(card);
    lv_obj_set_size(bp, 56, 34);
    lv_obj_align(bp, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(bp, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(bp, UI_COL_ORANGE, LV_PART_MAIN);
    lv_obj_set_style_border_width(bp, 1, LV_PART_MAIN);
    ui_make_touch_friendly(bp);
    lv_obj_add_event_cb(bp, on_delta, LV_EVENT_CLICKED, (void *)(intptr_t)(sys_id == 1 ? 1 : 2));
    lv_obj_t *pl = lv_label_create(bp); lv_label_set_text(pl, LV_SYMBOL_PLUS); lv_obj_center(pl);

    return card;
}

void ui_heaterScreen_screen_init(void) {
    ui_heaterScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_heaterScreen);
    ui_create_sub_topbar(ui_heaterScreen, "HEATER", true, on_back, NULL, &s_ttLbl, &s_wifiLbl);

    lv_obj_t *body = ui_create_scroll_body(ui_heaterScreen, 28);
    s_jCard = make_heater_card(body, "Jacuzzi Heater & Target", 1, &s_jSw, &s_jTempLbl);
    s_pCard = make_heater_card(body, "Pool Heat Pump & Target", 2, &s_pSw, &s_pTempLbl);
    ui_heaterScreen_refresh();
}

void ui_heaterScreen_refresh(void) {
    if (!ui_heaterScreen) return;
    if (s_wifiLbl) lv_obj_set_style_text_color(s_wifiLbl, g_runtime.wifiConnected ? UI_COL_GREEN_BRIGHT : UI_COL_MUTED, LV_PART_MAIN);
    if (s_ttLbl) {
        char dt[24], b[44];
        hw_get_formatted_datetime(dt, sizeof(dt));
        snprintf(b, sizeof(b), "%s | %.1f%s", dt, app_display_temp(g_runtime.jacuzziCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_ttLbl, b);
    }
    if (s_jCard) {
        if (g_settings.systemMode == SYS_MODE_POOL_ONLY) lv_obj_add_flag(s_jCard, LV_OBJ_FLAG_HIDDEN);
        else                                             lv_obj_clear_flag(s_jCard, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_pCard) {
        if (g_settings.systemMode == SYS_MODE_JACUZZI_ONLY) lv_obj_add_flag(s_pCard, LV_OBJ_FLAG_HIDDEN);
        else                                                lv_obj_clear_flag(s_pCard, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_jSw) { if (g_runtime.jacuzziHeaterOn) lv_obj_add_state(s_jSw, LV_STATE_CHECKED); else lv_obj_clear_state(s_jSw, LV_STATE_CHECKED); }
    if (s_pSw) { if (g_runtime.poolHeaterOn)    lv_obj_add_state(s_pSw, LV_STATE_CHECKED); else lv_obj_clear_state(s_pSw, LV_STATE_CHECKED); }
    if (s_jTempLbl) { char b[20]; snprintf(b, sizeof(b), "%.1f%s", app_display_temp(g_runtime.jacuzziTargetTempC), app_temp_unit_str()); lv_label_set_text(s_jTempLbl, b); }
    if (s_pTempLbl) { char b[20]; snprintf(b, sizeof(b), "%.1f%s", app_display_temp(g_runtime.poolTargetTempC), app_temp_unit_str()); lv_label_set_text(s_pTempLbl, b); }
}

#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_jetsPumpsScreen = NULL;

static lv_obj_t * s_wifiLbl = NULL;
static lv_obj_t * s_ttLbl   = NULL;

typedef struct {
    lv_obj_t *card;
    lv_obj_t *sw;
    lv_obj_t *sld;
    lv_obj_t *pct;
} PumpRow;

static PumpRow s_rows[6]; // 0=jJets, 1=jWave, 2=jBlower, 3=pPump, 4=pWave, 5=pAux2

static void on_back(lv_event_t *e) { ui_open_main_screen(); }

static void on_sw(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    if (i == 0) g_runtime.jacuzziJetsOn  = on;
    if (i == 1) g_runtime.jacuzziWaveOn  = on;
    if (i == 2) g_runtime.jacuzziBlowerOn = on;
    if (i == 3) g_runtime.poolPumpOn     = on;
    if (i == 4) g_runtime.poolWaveOn     = on;
    if (i == 5) g_runtime.poolAuxPump2On = on;
    ui_jetsPumpsScreen_refresh();
}

static void on_sld(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    uint8_t v = (uint8_t)lv_slider_get_value(lv_event_get_target(e));
    if (i == 0) { g_runtime.jacuzziJetsPct   = v; g_runtime.jacuzziJetsOn   = (v > 0); }
    if (i == 1) { g_runtime.jacuzziWavePct   = v; g_runtime.jacuzziWaveOn   = (v > 0); }
    if (i == 2) { g_runtime.jacuzziBlowerPct = v; g_runtime.jacuzziBlowerOn = (v > 0); }
    if (i == 3) { g_runtime.poolPumpPct      = v; g_runtime.poolPumpOn      = (v > 0); }
    if (i == 4) { g_runtime.poolWavePct      = v; g_runtime.poolWaveOn      = (v > 0); }
    if (i == 5) { g_runtime.poolAuxPump2Pct  = v; g_runtime.poolAuxPump2On  = (v > 0); }
    ui_jetsPumpsScreen_refresh();
}

static void add_row(lv_obj_t *body, int idx, const char *title, lv_color_t col) {
    lv_obj_t *c = ui_create_card(body, col, 68);
    s_rows[idx].card = c;

    lv_obj_t *lbl = lv_label_create(c);
    lv_label_set_text(lbl, title);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    s_rows[idx].pct = lv_label_create(c);
    lv_label_set_text(s_rows[idx].pct, "0%");
    lv_obj_set_style_text_font(s_rows[idx].pct, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_rows[idx].pct, col, LV_PART_MAIN);
    lv_obj_align(s_rows[idx].pct, LV_ALIGN_TOP_RIGHT, -54, 0);

    s_rows[idx].sw = lv_switch_create(c);
    lv_obj_set_size(s_rows[idx].sw, 44, 22);
    lv_obj_align(s_rows[idx].sw, LV_ALIGN_TOP_RIGHT, 0, -2);
    lv_obj_set_style_bg_color(s_rows[idx].sw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_rows[idx].sw, col, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_rows[idx].sw);
    lv_obj_add_event_cb(s_rows[idx].sw, on_sw, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)idx);

    s_rows[idx].sld = lv_slider_create(c);
    lv_obj_set_size(s_rows[idx].sld, lv_pct(96), 10);
    lv_obj_align(s_rows[idx].sld, LV_ALIGN_BOTTOM_MID, 0, -2);
    lv_slider_set_range(s_rows[idx].sld, 0, 100);
    lv_obj_set_style_bg_color(s_rows[idx].sld, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_rows[idx].sld, col, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_rows[idx].sld, UI_COL_WHITE, LV_PART_KNOB);
    ui_make_touch_friendly(s_rows[idx].sld);
    lv_obj_add_event_cb(s_rows[idx].sld, on_sld, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)idx);
}

void ui_jetsPumpsScreen_screen_init(void) {
    ui_jetsPumpsScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_jetsPumpsScreen);
    ui_create_sub_topbar(ui_jetsPumpsScreen, "JETS & PUMPS", true, on_back, NULL, &s_ttLbl, &s_wifiLbl);

    lv_obj_t *body = ui_create_scroll_body(ui_jetsPumpsScreen, 28);
    add_row(body, 0, "Jacuzzi Hydro Jets (0-100%)", UI_COL_CYAN);
    add_row(body, 1, "Jacuzzi Wave Mode (0-100%)", UI_COL_AMBER);
    add_row(body, 2, "Jacuzzi Air Blower (0-100%)", UI_COL_CYAN);
    add_row(body, 3, "Pool Filtration Pump (0-100%)", UI_COL_CYAN);
    add_row(body, 4, "Pool Wave / Swim Current", UI_COL_AMBER);
    add_row(body, 5, "Commercial Aux Pump 2", UI_COL_GREEN_BRIGHT);

    ui_jetsPumpsScreen_refresh();
}

void ui_jetsPumpsScreen_refresh(void) {
    if (!ui_jetsPumpsScreen) return;
    if (s_wifiLbl) lv_obj_set_style_text_color(s_wifiLbl, g_runtime.wifiConnected ? UI_COL_GREEN_BRIGHT : UI_COL_MUTED, LV_PART_MAIN);
    if (s_ttLbl) {
        char dt[24], b[44];
        hw_get_formatted_datetime(dt, sizeof(dt));
        snprintf(b, sizeof(b), "%s | %.1f%s", dt, app_display_temp(g_runtime.jacuzziCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_ttLbl, b);
    }

    bool showJ = (g_settings.systemMode != SYS_MODE_POOL_ONLY);
    bool showP = (g_settings.systemMode != SYS_MODE_JACUZZI_ONLY);
    bool showC = showP && (g_settings.scaleMode == SCALE_COMMERCIAL);

    for (int i = 0; i < 3; i++) {
        if (showJ) lv_obj_clear_flag(s_rows[i].card, LV_OBJ_FLAG_HIDDEN);
        else       lv_obj_add_flag(s_rows[i].card, LV_OBJ_FLAG_HIDDEN);
    }
    for (int i = 3; i < 5; i++) {
        if (showP) lv_obj_clear_flag(s_rows[i].card, LV_OBJ_FLAG_HIDDEN);
        else       lv_obj_add_flag(s_rows[i].card, LV_OBJ_FLAG_HIDDEN);
    }
    if (showC) lv_obj_clear_flag(s_rows[5].card, LV_OBJ_FLAG_HIDDEN);
    else       lv_obj_add_flag(s_rows[5].card, LV_OBJ_FLAG_HIDDEN);

    bool ons[6] = { g_runtime.jacuzziJetsOn, g_runtime.jacuzziWaveOn, g_runtime.jacuzziBlowerOn,
                    g_runtime.poolPumpOn, g_runtime.poolWaveOn, g_runtime.poolAuxPump2On };
    uint8_t pcts[6] = { g_runtime.jacuzziJetsPct, g_runtime.jacuzziWavePct, g_runtime.jacuzziBlowerPct,
                        g_runtime.poolPumpPct, g_runtime.poolWavePct, g_runtime.poolAuxPump2Pct };

    for (int i = 0; i < 6; i++) {
        if (ons[i]) lv_obj_add_state(s_rows[i].sw, LV_STATE_CHECKED);
        else        lv_obj_clear_state(s_rows[i].sw, LV_STATE_CHECKED);
        lv_slider_set_value(s_rows[i].sld, pcts[i], LV_ANIM_OFF);
        lv_label_set_text_fmt(s_rows[i].pct, "%u%%", ons[i] ? pcts[i] : 0);
    }
}

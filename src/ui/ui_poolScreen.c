#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_poolScreen = NULL;

static lv_obj_t * s_facLbl       = NULL;
static lv_obj_t * s_wifiLbl      = NULL;
static lv_obj_t * s_ttLbl        = NULL;

static lv_obj_t * s_arc          = NULL;
static lv_obj_t * s_curTempLbl   = NULL;
static lv_obj_t * s_tgtTempLbl   = NULL;
static lv_obj_t * s_pumpSw       = NULL;
static lv_obj_t * s_chlorPillLbl = NULL;
static lv_obj_t * s_waterBar     = NULL;
static lv_obj_t * s_waterLbl     = NULL;
static lv_obj_t * s_lightsSw     = NULL;
static lv_obj_t * s_ecoSw        = NULL;

// Extended scroll controls below fold
static lv_obj_t * s_pumpSld      = NULL;
static lv_obj_t * s_pumpPctLbl   = NULL;
static lv_obj_t * s_waveSw       = NULL;
static lv_obj_t * s_waveSld      = NULL;
static lv_obj_t * s_wavePctLbl   = NULL;
static lv_obj_t * s_skimmerSw    = NULL;
static lv_obj_t * s_auxCard      = NULL;
static lv_obj_t * s_auxSw        = NULL;
static lv_obj_t * s_auxSld       = NULL;
static lv_obj_t * s_auxPctLbl    = NULL;

static bool s_ecoMode = false;

static void on_back(lv_event_t *e) {
    ui_open_main_screen();
}

static void on_temp_delta(lv_event_t *e) {
    int delta = (int)(intptr_t)lv_event_get_user_data(e);
    g_runtime.poolTargetTempC += (delta > 0 ? 0.5f : -0.5f);
    if (g_runtime.poolTargetTempC < 15.0f) g_runtime.poolTargetTempC = 15.0f;
    if (g_runtime.poolTargetTempC > 38.0f) g_runtime.poolTargetTempC = 38.0f;
    ui_poolScreen_refresh();
}

static void on_chlor_delta(lv_event_t *e) {
    int delta = (int)(intptr_t)lv_event_get_user_data(e);
    int v = (int)g_runtime.chlorinatorPct + (delta > 0 ? 10 : -10);
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    g_runtime.chlorinatorPct = (uint8_t)v;
    ui_poolScreen_refresh();
}

static void on_sw_changed(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    switch (id) {
        case 1: g_runtime.poolPumpOn     = on; break;
        case 2: g_runtime.lightsOn       = on; break;
        case 3: s_ecoMode                = on; break;
        case 4: g_runtime.poolWaveOn     = on; break;
        case 5: g_runtime.poolSkimmerOn  = on; break;
        case 6: g_runtime.poolAuxPump2On = on; break;
        default: break;
    }
    ui_poolScreen_refresh();
}

static void on_sld_changed(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    uint8_t val = (uint8_t)lv_slider_get_value(lv_event_get_target(e));
    if (id == 1) { g_runtime.poolPumpPct = val; g_runtime.poolPumpOn = (val > 0); }
    if (id == 4) { g_runtime.poolWavePct = val; g_runtime.poolWaveOn = (val > 0); }
    if (id == 6) { g_runtime.poolAuxPump2Pct = val; g_runtime.poolAuxPump2On = (val > 0); }
    ui_poolScreen_refresh();
}

static lv_obj_t * make_round_pm_btn(lv_obj_t *parent, const char *sym, lv_coord_t x, lv_coord_t y,
                                    lv_event_cb_t cb, intptr_t arg) {
    lv_obj_t *b = lv_btn_create(parent);
    lv_obj_set_size(b, 30, 30);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(b, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(b, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(b, 1, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(b, 0, LV_PART_MAIN);
    ui_make_touch_friendly(b);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, (void *)arg);

    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, sym);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(l, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_center(l);
    return b;
}

static lv_obj_t * add_ext_slider(lv_obj_t *parent, const char *title, lv_color_t col, int id,
                                 lv_obj_t **out_sw, lv_obj_t **out_sld, lv_obj_t **out_pct) {
    lv_obj_t *c = ui_create_card(parent, col, 68);
    lv_obj_t *lbl = lv_label_create(c);
    lv_label_set_text(lbl, title);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *pct = lv_label_create(c);
    lv_label_set_text(pct, "0%");
    lv_obj_set_style_text_font(pct, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(pct, col, LV_PART_MAIN);
    lv_obj_align(pct, LV_ALIGN_TOP_RIGHT, -54, 0);
    *out_pct = pct;

    lv_obj_t *sw = lv_switch_create(c);
    lv_obj_set_size(sw, 44, 22);
    lv_obj_align(sw, LV_ALIGN_TOP_RIGHT, 0, -2);
    lv_obj_set_style_bg_color(sw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw, col, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(sw);
    lv_obj_add_event_cb(sw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)id);
    *out_sw = sw;

    lv_obj_t *sld = lv_slider_create(c);
    lv_obj_set_size(sld, lv_pct(96), 10);
    lv_obj_align(sld, LV_ALIGN_BOTTOM_MID, 0, -2);
    lv_slider_set_range(sld, 0, 100);
    lv_obj_set_style_bg_color(sld, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sld, col, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sld, UI_COL_WHITE, LV_PART_KNOB);
    ui_make_touch_friendly(sld);
    lv_obj_add_event_cb(sld, on_sld_changed, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)id);
    *out_sld = sld;
    return c;
}

void ui_poolScreen_screen_init(void) {
    ui_poolScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_poolScreen);

    // Topbar matching Image 2: [VILLA JACUZZI] [< Back] [18:30 | 38.5C]
    ui_create_sub_topbar(ui_poolScreen, g_settings.facilityName, false, on_back,
                         &s_facLbl, &s_ttLbl, &s_wifiLbl);

    // Vertical scrollable container below topbar
    lv_obj_t *scroll = lv_obj_create(ui_poolScreen);
    lv_obj_remove_style_all(scroll);
    lv_obj_set_size(scroll, 320, 212);
    lv_obj_set_pos(scroll, 0, 28);
    lv_obj_set_scroll_dir(scroll, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(scroll, LV_SCROLLBAR_MODE_AUTO);

    // ---- Page 1 (Image 2 Exact Layout, y=0..210) ----
    lv_obj_t *p1 = lv_obj_create(scroll);
    lv_obj_remove_style_all(p1);
    lv_obj_set_size(p1, 320, 210);
    lv_obj_set_pos(p1, 0, 0);
    lv_obj_clear_flag(p1, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *hdrW = lv_label_create(p1);
    lv_label_set_text(hdrW, "POOL");
    lv_obj_set_style_text_font(hdrW, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(hdrW, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(hdrW, 92, 2);

    lv_obj_t *hdrC = lv_label_create(p1);
    lv_label_set_text(hdrC, "PARAMETERS");
    lv_obj_set_style_text_font(hdrC, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(hdrC, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_pos(hdrC, 138, 2);

    // Left: Pool Temp Gauge
    lv_obj_t *ptLbl = lv_label_create(p1);
    lv_label_set_text(ptLbl, "Pool Temp");
    lv_obj_set_style_text_font(ptLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(ptLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(ptLbl, 46, 22);

    s_arc = lv_arc_create(p1);
    lv_obj_set_size(s_arc, 114, 114);
    lv_obj_set_pos(s_arc, 22, 42);
    lv_arc_set_rotation(s_arc, 135);
    lv_arc_set_bg_angles(s_arc, 0, 270);
    lv_arc_set_range(s_arc, 15, 40);
    lv_obj_clear_flag(s_arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(s_arc, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_arc, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_arc, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_arc, UI_COL_CYAN, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_arc, UI_COL_WHITE, LV_PART_KNOB);
    lv_obj_set_style_border_color(s_arc, UI_COL_CYAN, LV_PART_KNOB);
    lv_obj_set_style_border_width(s_arc, 2, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_arc, 2, LV_PART_KNOB);

    lv_obj_t *cLbl = lv_label_create(p1);
    lv_label_set_text(cLbl, "Current");
    lv_obj_set_style_text_font(cLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(cLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_set_pos(cLbl, 59, 68);

    s_curTempLbl = lv_label_create(p1);
    lv_label_set_text(s_curTempLbl, "26.5\xC2\xB0" "C");
    lv_obj_set_style_text_font(s_curTempLbl, &lv_font_montserrat_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_curTempLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(s_curTempLbl, 44, 84);

    s_tgtTempLbl = lv_label_create(p1);
    lv_label_set_text(s_tgtTempLbl, "Target 29.0\xC2\xB0" "C");
    lv_obj_set_style_text_font(s_tgtTempLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_tgtTempLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_set_pos(s_tgtTempLbl, 48, 114);

    ui_draw_heat_icon(p1, 69, 132);
    make_round_pm_btn(p1, LV_SYMBOL_MINUS, 22, 134, on_temp_delta, -1);
    make_round_pm_btn(p1, LV_SYMBOL_PLUS, 108, 134, on_temp_delta, 1);

    // Right Top: Filter Pump Card (Amber border)
    lv_obj_t *fpCard = lv_obj_create(p1);
    lv_obj_set_size(fpCard, 156, 36);
    lv_obj_set_pos(fpCard, 156, 24);
    lv_obj_clear_flag(fpCard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(fpCard, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(fpCard, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(fpCard, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(fpCard, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_all(fpCard, 6, LV_PART_MAIN);

    lv_obj_t *fpLbl = lv_label_create(fpCard);
    lv_label_set_text(fpLbl, "Filter Pump");
    lv_obj_set_style_text_font(fpLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(fpLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(fpLbl, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *afSlot = lv_obj_create(fpCard);
    lv_obj_remove_style_all(afSlot);
    lv_obj_set_size(afSlot, 18, 15);
    lv_obj_align(afSlot, LV_ALIGN_LEFT_MID, 76, 0);
    lv_obj_clear_flag(afSlot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    ui_draw_airflow_icon(afSlot, UI_COL_WHITE);

    s_pumpSw = lv_switch_create(fpCard);
    lv_obj_set_size(s_pumpSw, 42, 22);
    lv_obj_align(s_pumpSw, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(s_pumpSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_pumpSw, UI_COL_CYAN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_pumpSw);
    lv_obj_add_event_cb(s_pumpSw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)1);

    // Right Mid: Chlorination - Optimal +
    lv_obj_t *chTitle = lv_label_create(p1);
    lv_label_set_text(chTitle, "Chlorination");
    lv_obj_set_style_text_font(chTitle, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(chTitle, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(chTitle, 158, 66);

    make_round_pm_btn(p1, LV_SYMBOL_MINUS, 158, 84, on_chlor_delta, -1);

    lv_obj_t *chPill = lv_obj_create(p1);
    lv_obj_set_size(chPill, 82, 26);
    lv_obj_set_pos(chPill, 193, 86);
    lv_obj_clear_flag(chPill, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(chPill, lv_color_hex(0x0D3B26), LV_PART_MAIN);
    lv_obj_set_style_border_color(chPill, UI_COL_GREEN_BRIGHT, LV_PART_MAIN);
    lv_obj_set_style_border_width(chPill, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(chPill, 13, LV_PART_MAIN);
    s_chlorPillLbl = lv_label_create(chPill);
    lv_label_set_text(s_chlorPillLbl, "Optimal");
    lv_obj_set_style_text_font(s_chlorPillLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_chlorPillLbl, UI_COL_GREEN_BRIGHT, LV_PART_MAIN);
    lv_obj_center(s_chlorPillLbl);

    make_round_pm_btn(p1, LV_SYMBOL_PLUS, 280, 84, on_chlor_delta, 1);

    // Right Lower: Water Level Bar
    lv_obj_t *wlTitle = lv_label_create(p1);
    lv_label_set_text(wlTitle, "Water Level");
    lv_obj_set_style_text_font(wlTitle, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(wlTitle, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(wlTitle, 158, 120);

    s_waterBar = lv_bar_create(p1);
    lv_obj_set_size(s_waterBar, 154, 24);
    lv_obj_set_pos(s_waterBar, 158, 138);
    lv_bar_set_range(s_waterBar, 0, 100);
    lv_bar_set_value(s_waterBar, 92, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_waterBar, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_waterBar, UI_COL_CYAN, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_waterBar, 12, LV_PART_MAIN);
    lv_obj_set_style_radius(s_waterBar, 12, LV_PART_INDICATOR);

    s_waterLbl = lv_label_create(s_waterBar);
    lv_label_set_text(s_waterLbl, "Normal (92%)");
    lv_obj_set_style_text_font(s_waterLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_waterLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_center(s_waterLbl);

    // Bottom Row: POOL LIGHTS (Amber) + ECO MODE
    lv_obj_t *plCard = lv_obj_create(p1);
    lv_obj_set_size(plCard, 162, 34);
    lv_obj_set_pos(plCard, 8, 170);
    lv_obj_clear_flag(plCard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(plCard, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(plCard, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(plCard, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(plCard, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_all(plCard, 4, LV_PART_MAIN);

    lv_obj_t *bslot = lv_obj_create(plCard);
    lv_obj_remove_style_all(bslot);
    lv_obj_set_size(bslot, 22, 22);
    lv_obj_align(bslot, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_clear_flag(bslot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    ui_draw_bulb_graphic(bslot, UI_COL_AMBER);

    lv_obj_t *plLbl = lv_label_create(plCard);
    lv_label_set_text(plLbl, "POOL LIGHTS");
    lv_obj_set_style_text_font(plLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(plLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(plLbl, LV_ALIGN_LEFT_MID, 24, 0);

    s_lightsSw = lv_switch_create(plCard);
    lv_obj_set_size(s_lightsSw, 42, 22);
    lv_obj_align(s_lightsSw, LV_ALIGN_RIGHT_MID, -2, 0);
    lv_obj_set_style_bg_color(s_lightsSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_lightsSw, UI_COL_AMBER, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_lightsSw);
    lv_obj_add_event_cb(s_lightsSw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)2);

    lv_obj_t *ecoCard = lv_obj_create(p1);
    lv_obj_set_size(ecoCard, 138, 34);
    lv_obj_set_pos(ecoCard, 174, 170);
    lv_obj_clear_flag(ecoCard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ecoCard, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(ecoCard, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_border_width(ecoCard, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(ecoCard, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_all(ecoCard, 4, LV_PART_MAIN);

    lv_obj_t *eLbl = lv_label_create(ecoCard);
    lv_label_set_text(eLbl, "ECO MODE");
    lv_obj_set_style_text_font(eLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(eLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(eLbl, LV_ALIGN_LEFT_MID, 4, 0);

    s_ecoSw = lv_switch_create(ecoCard);
    lv_obj_set_size(s_ecoSw, 42, 22);
    lv_obj_align(s_ecoSw, LV_ALIGN_RIGHT_MID, -2, 0);
    lv_obj_set_style_bg_color(s_ecoSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_ecoSw, UI_COL_GREEN_BRIGHT, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_ecoSw);
    lv_obj_add_event_cb(s_ecoSw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)3);

    // ---- Page 2 (Scroll down for 0-100% Wave, Pump, Skimmer & Commercial controls) ----
    lv_obj_t *p2 = lv_obj_create(scroll);
    lv_obj_remove_style_all(p2);
    lv_obj_set_width(p2, 320);
    lv_obj_set_height(p2, LV_SIZE_CONTENT);
    lv_obj_set_pos(p2, 0, 214);
    lv_obj_set_flex_flow(p2, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(p2, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_row(p2, 8, LV_PART_MAIN);

    lv_obj_t *p1dummy;
    add_ext_slider(p2, "Filter Pump Speed (VFD/PWM)", UI_COL_CYAN, 1, &p1dummy, &s_pumpSld, &s_pumpPctLbl);
    add_ext_slider(p2, "Wave / Swim Current Creation", UI_COL_AMBER, 4, &s_waveSw, &s_waveSld, &s_wavePctLbl);

    lv_obj_t *skim = ui_create_card(p2, UI_COL_CYAN, 48);
    lv_obj_t *skl = lv_label_create(skim);
    lv_label_set_text(skl, "Surface Skimmer & Cleaning");
    lv_obj_set_style_text_font(skl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(skl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(skl, LV_ALIGN_LEFT_MID, 0, 0);
    s_skimmerSw = lv_switch_create(skim);
    lv_obj_set_size(s_skimmerSw, 46, 24);
    lv_obj_align(s_skimmerSw, LV_ALIGN_RIGHT_MID, 0, 0);
    ui_make_touch_friendly(s_skimmerSw);
    lv_obj_add_event_cb(s_skimmerSw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)5);

    s_auxCard = add_ext_slider(p2, "Aux Booster Pump 2 (Commercial)", UI_COL_GREEN_BRIGHT, 6,
                               &s_auxSw, &s_auxSld, &s_auxPctLbl);

    ui_poolScreen_refresh();
}

void ui_poolScreen_refresh(void) {
    if (!ui_poolScreen) return;

    if (s_facLbl) lv_label_set_text(s_facLbl, g_settings.facilityName);
    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN_BRIGHT : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_ttLbl) {
        char dt[24], buf[44];
        hw_get_formatted_datetime(dt, sizeof(dt));
        snprintf(buf, sizeof(buf), "%s | %.1f%s", dt,
                 app_display_temp(g_runtime.poolCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_ttLbl, buf);
    }

    if (s_arc) lv_arc_set_value(s_arc, (int16_t)g_runtime.poolCurrentTempC);
    if (s_curTempLbl) {
        char b[20];
        snprintf(b, sizeof(b), "%.1f%s", app_display_temp(g_runtime.poolCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_curTempLbl, b);
    }
    if (s_tgtTempLbl) {
        char b[24];
        snprintf(b, sizeof(b), "Target %.1f%s", app_display_temp(g_runtime.poolTargetTempC), app_temp_unit_str());
        lv_label_set_text(s_tgtTempLbl, b);
    }

    if (s_pumpSw)    { if (g_runtime.poolPumpOn)     lv_obj_add_state(s_pumpSw, LV_STATE_CHECKED);    else lv_obj_clear_state(s_pumpSw, LV_STATE_CHECKED); }
    if (s_lightsSw)  { if (g_runtime.lightsOn)       lv_obj_add_state(s_lightsSw, LV_STATE_CHECKED);  else lv_obj_clear_state(s_lightsSw, LV_STATE_CHECKED); }
    if (s_ecoSw)     { if (s_ecoMode)                lv_obj_add_state(s_ecoSw, LV_STATE_CHECKED);     else lv_obj_clear_state(s_ecoSw, LV_STATE_CHECKED); }
    if (s_waveSw)    { if (g_runtime.poolWaveOn)     lv_obj_add_state(s_waveSw, LV_STATE_CHECKED);    else lv_obj_clear_state(s_waveSw, LV_STATE_CHECKED); }
    if (s_skimmerSw) { if (g_runtime.poolSkimmerOn)  lv_obj_add_state(s_skimmerSw, LV_STATE_CHECKED); else lv_obj_clear_state(s_skimmerSw, LV_STATE_CHECKED); }
    if (s_auxSw)     { if (g_runtime.poolAuxPump2On) lv_obj_add_state(s_auxSw, LV_STATE_CHECKED);     else lv_obj_clear_state(s_auxSw, LV_STATE_CHECKED); }

    if (s_chlorPillLbl) {
        if (g_runtime.chlorinatorPct >= 75)      lv_label_set_text_fmt(s_chlorPillLbl, "Boost %u%%", g_runtime.chlorinatorPct);
        else if (g_runtime.chlorinatorPct >= 30) lv_label_set_text(s_chlorPillLbl, "Optimal");
        else                                     lv_label_set_text_fmt(s_chlorPillLbl, "Low %u%%", g_runtime.chlorinatorPct);
    }

    if (s_pumpSld) lv_slider_set_value(s_pumpSld, g_runtime.poolPumpPct, LV_ANIM_OFF);
    if (s_waveSld) lv_slider_set_value(s_waveSld, g_runtime.poolWavePct, LV_ANIM_OFF);
    if (s_auxSld)  lv_slider_set_value(s_auxSld, g_runtime.poolAuxPump2Pct, LV_ANIM_OFF);

    if (s_pumpPctLbl) lv_label_set_text_fmt(s_pumpPctLbl, "%u%%", g_runtime.poolPumpOn ? g_runtime.poolPumpPct : 0);
    if (s_wavePctLbl) lv_label_set_text_fmt(s_wavePctLbl, "%u%%", g_runtime.poolWaveOn ? g_runtime.poolWavePct : 0);
    if (s_auxPctLbl)  lv_label_set_text_fmt(s_auxPctLbl, "%u%%", g_runtime.poolAuxPump2On ? g_runtime.poolAuxPump2Pct : 0);

    if (s_auxCard) {
        if (g_settings.scaleMode == SCALE_COMMERCIAL) lv_obj_clear_flag(s_auxCard, LV_OBJ_FLAG_HIDDEN);
        else                                          lv_obj_add_flag(s_auxCard, LV_OBJ_FLAG_HIDDEN);
    }
}

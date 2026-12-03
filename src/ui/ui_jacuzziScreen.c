#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_jacuzziScreen = NULL;

static lv_obj_t * s_facLbl       = NULL;
static lv_obj_t * s_wifiLbl      = NULL;
static lv_obj_t * s_ttLbl        = NULL;

static lv_obj_t * s_arc          = NULL;
static lv_obj_t * s_curTempLbl   = NULL;
static lv_obj_t * s_tgtTempLbl   = NULL;
static lv_obj_t * s_blowerSw     = NULL;
static lv_obj_t * s_jetsPillLbl  = NULL;
static lv_obj_t * s_ozoneBtn     = NULL;
static lv_obj_t * s_ozoneLbl     = NULL;
static lv_obj_t * s_lightsSw     = NULL;
static lv_obj_t * s_heaterSw     = NULL;

// Extended scroll controls below fold
static lv_obj_t * s_jetsSld      = NULL;
static lv_obj_t * s_jetsPctLbl   = NULL;
static lv_obj_t * s_waveSw       = NULL;
static lv_obj_t * s_waveSld      = NULL;
static lv_obj_t * s_wavePctLbl   = NULL;
static lv_obj_t * s_blowerSld    = NULL;
static lv_obj_t * s_blowerPctLbl = NULL;
static lv_obj_t * s_waterfallSw  = NULL;

static void on_back(lv_event_t *e) {
    ui_open_main_screen();
}

static void on_temp_delta(lv_event_t *e) {
    int delta = (int)(intptr_t)lv_event_get_user_data(e);
    g_runtime.jacuzziTargetTempC += (delta > 0 ? 0.5f : -0.5f);
    if (g_runtime.jacuzziTargetTempC < 20.0f) g_runtime.jacuzziTargetTempC = 20.0f;
    if (g_runtime.jacuzziTargetTempC > 42.0f) g_runtime.jacuzziTargetTempC = 42.0f;
    ui_jacuzziScreen_refresh();
}

static void on_jets_step(lv_event_t *e) {
    int delta = (int)(intptr_t)lv_event_get_user_data(e);
    int v = (int)g_runtime.jacuzziJetsPct + (delta > 0 ? 25 : -25);
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    g_runtime.jacuzziJetsPct = (uint8_t)v;
    g_runtime.jacuzziJetsOn  = (v > 0);
    ui_jacuzziScreen_refresh();
}

static void on_ozone_toggle(lv_event_t *e) {
    g_runtime.jacuzziOzoneOn = !g_runtime.jacuzziOzoneOn;
    ui_jacuzziScreen_refresh();
}

static void on_sw_changed(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    switch (id) {
        case 1: g_runtime.jacuzziBlowerOn    = on; break;
        case 2: g_runtime.lightsOn           = on; break;
        case 3: g_runtime.jacuzziHeaterOn    = on; break;
        case 4: g_runtime.jacuzziWaveOn      = on; break;
        case 5: g_runtime.jacuzziWaterfallOn = on; break;
        default: break;
    }
    ui_jacuzziScreen_refresh();
}

static void on_sld_changed(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    uint8_t val = (uint8_t)lv_slider_get_value(lv_event_get_target(e));
    if (id == 1) { g_runtime.jacuzziJetsPct = val; g_runtime.jacuzziJetsOn = (val > 0); }
    if (id == 2) { g_runtime.jacuzziWavePct = val; g_runtime.jacuzziWaveOn = (val > 0); }
    if (id == 3) { g_runtime.jacuzziBlowerPct = val; g_runtime.jacuzziBlowerOn = (val > 0); }
    ui_jacuzziScreen_refresh();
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

static void add_ext_slider(lv_obj_t *parent, const char *title, lv_color_t col, int id,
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

    if (out_sw) {
        lv_obj_t *sw = lv_switch_create(c);
        lv_obj_set_size(sw, 44, 22);
        lv_obj_align(sw, LV_ALIGN_TOP_RIGHT, 0, -2);
        lv_obj_set_style_bg_color(sw, UI_COL_TRACK, LV_PART_MAIN);
        lv_obj_set_style_bg_color(sw, col, LV_PART_INDICATOR | LV_STATE_CHECKED);
        ui_make_touch_friendly(sw);
        lv_obj_add_event_cb(sw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)(id == 2 ? 4 : 1));
        *out_sw = sw;
    }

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
}

void ui_jacuzziScreen_screen_init(void) {
    ui_jacuzziScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_jacuzziScreen);

    // Topbar matching Image 3: [VILLA JACUZZI] [< Back] [18:30 | 38.5C]
    ui_create_sub_topbar(ui_jacuzziScreen, g_settings.facilityName, false, on_back,
                         &s_facLbl, &s_ttLbl, &s_wifiLbl);

    lv_obj_t *scroll = lv_obj_create(ui_jacuzziScreen);
    lv_obj_remove_style_all(scroll);
    lv_obj_set_size(scroll, 320, 212);
    lv_obj_set_pos(scroll, 0, 28);
    lv_obj_set_scroll_dir(scroll, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(scroll, LV_SCROLLBAR_MODE_AUTO);

    // ---- Page 1 (Image 3 Exact Layout) ----
    lv_obj_t *p1 = lv_obj_create(scroll);
    lv_obj_remove_style_all(p1);
    lv_obj_set_size(p1, 320, 210);
    lv_obj_set_pos(p1, 0, 0);
    lv_obj_clear_flag(p1, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *hdrW = lv_label_create(p1);
    lv_label_set_text(hdrW, "JACUZZI");
    lv_obj_set_style_text_font(hdrW, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(hdrW, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(hdrW, 74, 2);

    lv_obj_t *hdrC = lv_label_create(p1);
    lv_label_set_text(hdrC, "PARAMETERS");
    lv_obj_set_style_text_font(hdrC, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(hdrC, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_pos(hdrC, 142, 2);

    // Left: Water Temp Gauge
    lv_obj_t *wtLbl = lv_label_create(p1);
    lv_label_set_text(wtLbl, "Water Temp");
    lv_obj_set_style_text_font(wtLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(wtLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(wtLbl, 42, 22);

    s_arc = lv_arc_create(p1);
    lv_obj_set_size(s_arc, 114, 114);
    lv_obj_set_pos(s_arc, 22, 42);
    lv_arc_set_rotation(s_arc, 135);
    lv_arc_set_bg_angles(s_arc, 0, 270);
    lv_arc_set_range(s_arc, 20, 44);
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
    lv_label_set_text(s_curTempLbl, "38.5\xC2\xB0" "C");
    lv_obj_set_style_text_font(s_curTempLbl, &lv_font_montserrat_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_curTempLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(s_curTempLbl, 44, 84);

    s_tgtTempLbl = lv_label_create(p1);
    lv_label_set_text(s_tgtTempLbl, "Target 39.0\xC2\xB0" "C");
    lv_obj_set_style_text_font(s_tgtTempLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_tgtTempLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_set_pos(s_tgtTempLbl, 48, 114);

    ui_draw_heat_icon(p1, 69, 132);
    make_round_pm_btn(p1, LV_SYMBOL_MINUS, 22, 134, on_temp_delta, -1);
    make_round_pm_btn(p1, LV_SYMBOL_PLUS, 108, 134, on_temp_delta, 1);

    // Right Top: Air Blower (Amber border)
    lv_obj_t *abCard = lv_obj_create(p1);
    lv_obj_set_size(abCard, 156, 36);
    lv_obj_set_pos(abCard, 156, 24);
    lv_obj_clear_flag(abCard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(abCard, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(abCard, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(abCard, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(abCard, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_all(abCard, 6, LV_PART_MAIN);

    lv_obj_t *abLbl = lv_label_create(abCard);
    lv_label_set_text(abLbl, "Air Blower");
    lv_obj_set_style_text_font(abLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(abLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(abLbl, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *afSlot = lv_obj_create(abCard);
    lv_obj_remove_style_all(afSlot);
    lv_obj_set_size(afSlot, 18, 15);
    lv_obj_align(afSlot, LV_ALIGN_LEFT_MID, 76, 0);
    lv_obj_clear_flag(afSlot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    ui_draw_airflow_icon(afSlot, UI_COL_WHITE);

    s_blowerSw = lv_switch_create(abCard);
    lv_obj_set_size(s_blowerSw, 42, 22);
    lv_obj_align(s_blowerSw, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(s_blowerSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_blowerSw, UI_COL_CYAN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_blowerSw);
    lv_obj_add_event_cb(s_blowerSw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)1);

    // Right Mid: Hydro Jets - High +
    lv_obj_t *hjTitle = lv_label_create(p1);
    lv_label_set_text(hjTitle, "Hydro Jets");
    lv_obj_set_style_text_font(hjTitle, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(hjTitle, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(hjTitle, 158, 66);

    make_round_pm_btn(p1, LV_SYMBOL_MINUS, 158, 84, on_jets_step, -1);

    lv_obj_t *hjPill = lv_obj_create(p1);
    lv_obj_set_size(hjPill, 82, 26);
    lv_obj_set_pos(hjPill, 193, 86);
    lv_obj_clear_flag(hjPill, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(hjPill, lv_color_hex(0x0D3B26), LV_PART_MAIN);
    lv_obj_set_style_border_color(hjPill, UI_COL_GREEN_BRIGHT, LV_PART_MAIN);
    lv_obj_set_style_border_width(hjPill, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(hjPill, 13, LV_PART_MAIN);
    s_jetsPillLbl = lv_label_create(hjPill);
    lv_label_set_text(s_jetsPillLbl, "High");
    lv_obj_set_style_text_font(s_jetsPillLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_jetsPillLbl, UI_COL_GREEN_BRIGHT, LV_PART_MAIN);
    lv_obj_center(s_jetsPillLbl);

    make_round_pm_btn(p1, LV_SYMBOL_PLUS, 280, 84, on_jets_step, 1);

    // Right Lower: Ozone / Sanitizer ACTIVE pill button
    lv_obj_t *ozTitle = lv_label_create(p1);
    lv_label_set_text(ozTitle, "Ozone / Sanitizer");
    lv_obj_set_style_text_font(ozTitle, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(ozTitle, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(ozTitle, 158, 120);

    s_ozoneBtn = lv_btn_create(p1);
    lv_obj_set_size(s_ozoneBtn, 114, 24);
    lv_obj_set_pos(s_ozoneBtn, 178, 138);
    lv_obj_set_style_bg_color(s_ozoneBtn, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(s_ozoneBtn, UI_COL_GREEN_BRIGHT, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_ozoneBtn, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(s_ozoneBtn, 12, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(s_ozoneBtn, 0, LV_PART_MAIN);
    ui_make_touch_friendly(s_ozoneBtn);
    lv_obj_add_event_cb(s_ozoneBtn, on_ozone_toggle, LV_EVENT_CLICKED, NULL);

    s_ozoneLbl = lv_label_create(s_ozoneBtn);
    lv_label_set_text(s_ozoneLbl, "ACTIVE");
    lv_obj_set_style_text_font(s_ozoneLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_ozoneLbl, UI_COL_GREEN_BRIGHT, LV_PART_MAIN);
    lv_obj_center(s_ozoneLbl);

    // Bottom Row: RGB LIGHTS + HEATER
    lv_obj_t *rlCard = lv_obj_create(p1);
    lv_obj_set_size(rlCard, 162, 34);
    lv_obj_set_pos(rlCard, 8, 170);
    lv_obj_clear_flag(rlCard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(rlCard, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(rlCard, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(rlCard, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(rlCard, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_all(rlCard, 4, LV_PART_MAIN);

    lv_obj_t *bslot = lv_obj_create(rlCard);
    lv_obj_remove_style_all(bslot);
    lv_obj_set_size(bslot, 22, 22);
    lv_obj_align(bslot, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_clear_flag(bslot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    ui_draw_bulb_graphic(bslot, UI_COL_AMBER);

    lv_obj_t *rlLbl = lv_label_create(rlCard);
    lv_label_set_text(rlLbl, "RGB LIGHTS");
    lv_obj_set_style_text_font(rlLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(rlLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(rlLbl, LV_ALIGN_LEFT_MID, 24, 0);

    s_lightsSw = lv_switch_create(rlCard);
    lv_obj_set_size(s_lightsSw, 42, 22);
    lv_obj_align(s_lightsSw, LV_ALIGN_RIGHT_MID, -2, 0);
    lv_obj_set_style_bg_color(s_lightsSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_lightsSw, UI_COL_CYAN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_lightsSw);
    lv_obj_add_event_cb(s_lightsSw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)2);

    lv_obj_t *htCard = lv_obj_create(p1);
    lv_obj_set_size(htCard, 138, 34);
    lv_obj_set_pos(htCard, 174, 170);
    lv_obj_clear_flag(htCard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(htCard, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(htCard, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(htCard, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(htCard, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_all(htCard, 4, LV_PART_MAIN);

    lv_obj_t *htLbl = lv_label_create(htCard);
    lv_label_set_text(htLbl, "HEATER");
    lv_obj_set_style_text_font(htLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(htLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(htLbl, LV_ALIGN_LEFT_MID, 6, 0);

    s_heaterSw = lv_switch_create(htCard);
    lv_obj_set_size(s_heaterSw, 42, 22);
    lv_obj_align(s_heaterSw, LV_ALIGN_RIGHT_MID, -2, 0);
    lv_obj_set_style_bg_color(s_heaterSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_heaterSw, UI_COL_CYAN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_heaterSw);
    lv_obj_add_event_cb(s_heaterSw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)3);

    // ---- Page 2 (Scroll down for 0-100% Jets, Wave Creation, Air Blower & Waterfall) ----
    lv_obj_t *p2 = lv_obj_create(scroll);
    lv_obj_remove_style_all(p2);
    lv_obj_set_width(p2, 320);
    lv_obj_set_height(p2, LV_SIZE_CONTENT);
    lv_obj_set_pos(p2, 0, 214);
    lv_obj_set_flex_flow(p2, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(p2, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_row(p2, 8, LV_PART_MAIN);

    add_ext_slider(p2, "Hydro Jets Intensity (0-100%)", UI_COL_CYAN, 1, NULL, &s_jetsSld, &s_jetsPctLbl);
    add_ext_slider(p2, "Wave Creation Mode (0-100%)", UI_COL_AMBER, 2, &s_waveSw, &s_waveSld, &s_wavePctLbl);
    add_ext_slider(p2, "Air Blower Intensity (0-100%)", UI_COL_CYAN, 3, NULL, &s_blowerSld, &s_blowerPctLbl);

    lv_obj_t *wf = ui_create_card(p2, UI_COL_CYAN, 48);
    lv_obj_t *wfl = lv_label_create(wf);
    lv_label_set_text(wfl, "Waterfall & Neck Jets");
    lv_obj_set_style_text_font(wfl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(wfl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(wfl, LV_ALIGN_LEFT_MID, 0, 0);
    s_waterfallSw = lv_switch_create(wf);
    lv_obj_set_size(s_waterfallSw, 46, 24);
    lv_obj_align(s_waterfallSw, LV_ALIGN_RIGHT_MID, 0, 0);
    ui_make_touch_friendly(s_waterfallSw);
    lv_obj_add_event_cb(s_waterfallSw, on_sw_changed, LV_EVENT_VALUE_CHANGED, (void *)5);

    ui_jacuzziScreen_refresh();
}

void ui_jacuzziScreen_refresh(void) {
    if (!ui_jacuzziScreen) return;

    if (s_facLbl) lv_label_set_text(s_facLbl, g_settings.facilityName);
    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN_BRIGHT : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_ttLbl) {
        char dt[24], buf[44];
        hw_get_formatted_datetime(dt, sizeof(dt));
        snprintf(buf, sizeof(buf), "%s | %.1f%s", dt,
                 app_display_temp(g_runtime.jacuzziCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_ttLbl, buf);
    }

    if (s_arc) lv_arc_set_value(s_arc, (int16_t)g_runtime.jacuzziCurrentTempC);
    if (s_curTempLbl) {
        char b[20];
        snprintf(b, sizeof(b), "%.1f%s", app_display_temp(g_runtime.jacuzziCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_curTempLbl, b);
    }
    if (s_tgtTempLbl) {
        char b[24];
        snprintf(b, sizeof(b), "Target %.1f%s", app_display_temp(g_runtime.jacuzziTargetTempC), app_temp_unit_str());
        lv_label_set_text(s_tgtTempLbl, b);
    }

    if (s_blowerSw)    { if (g_runtime.jacuzziBlowerOn)    lv_obj_add_state(s_blowerSw, LV_STATE_CHECKED);    else lv_obj_clear_state(s_blowerSw, LV_STATE_CHECKED); }
    if (s_lightsSw)    { if (g_runtime.lightsOn)           lv_obj_add_state(s_lightsSw, LV_STATE_CHECKED);    else lv_obj_clear_state(s_lightsSw, LV_STATE_CHECKED); }
    if (s_heaterSw)    { if (g_runtime.jacuzziHeaterOn)    lv_obj_add_state(s_heaterSw, LV_STATE_CHECKED);    else lv_obj_clear_state(s_heaterSw, LV_STATE_CHECKED); }
    if (s_waveSw)      { if (g_runtime.jacuzziWaveOn)      lv_obj_add_state(s_waveSw, LV_STATE_CHECKED);      else lv_obj_clear_state(s_waveSw, LV_STATE_CHECKED); }
    if (s_waterfallSw) { if (g_runtime.jacuzziWaterfallOn) lv_obj_add_state(s_waterfallSw, LV_STATE_CHECKED); else lv_obj_clear_state(s_waterfallSw, LV_STATE_CHECKED); }

    if (s_jetsPillLbl) {
        if (!g_runtime.jacuzziJetsOn || g_runtime.jacuzziJetsPct == 0) lv_label_set_text(s_jetsPillLbl, "OFF");
        else if (g_runtime.jacuzziJetsPct <= 35) lv_label_set_text(s_jetsPillLbl, "Low");
        else if (g_runtime.jacuzziJetsPct <= 70) lv_label_set_text(s_jetsPillLbl, "Med");
        else lv_label_set_text(s_jetsPillLbl, "High");
    }

    if (s_ozoneBtn && s_ozoneLbl) {
        lv_label_set_text(s_ozoneLbl, g_runtime.jacuzziOzoneOn ? "ACTIVE" : "OFF");
        lv_obj_set_style_text_color(s_ozoneLbl,
            g_runtime.jacuzziOzoneOn ? UI_COL_GREEN_BRIGHT : UI_COL_MUTED, LV_PART_MAIN);
        lv_obj_set_style_border_color(s_ozoneBtn,
            g_runtime.jacuzziOzoneOn ? UI_COL_GREEN_BRIGHT : UI_COL_MUTED, LV_PART_MAIN);
    }

    if (s_jetsSld)   lv_slider_set_value(s_jetsSld, g_runtime.jacuzziJetsPct, LV_ANIM_OFF);
    if (s_waveSld)   lv_slider_set_value(s_waveSld, g_runtime.jacuzziWavePct, LV_ANIM_OFF);
    if (s_blowerSld) lv_slider_set_value(s_blowerSld, g_runtime.jacuzziBlowerPct, LV_ANIM_OFF);

    if (s_jetsPctLbl)   lv_label_set_text_fmt(s_jetsPctLbl, "%u%%", g_runtime.jacuzziJetsOn ? g_runtime.jacuzziJetsPct : 0);
    if (s_wavePctLbl)   lv_label_set_text_fmt(s_wavePctLbl, "%u%%", g_runtime.jacuzziWaveOn ? g_runtime.jacuzziWavePct : 0);
    if (s_blowerPctLbl) lv_label_set_text_fmt(s_blowerPctLbl, "%u%%", g_runtime.jacuzziBlowerOn ? g_runtime.jacuzziBlowerPct : 0);
}

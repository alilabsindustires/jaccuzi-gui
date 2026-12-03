#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_jacuzziScreen = NULL;

static lv_obj_t * s_wifiLbl      = NULL;
static lv_obj_t * s_timeLbl      = NULL;
static lv_obj_t * s_tempLbl      = NULL;
static lv_obj_t * s_heaterSw     = NULL;
static lv_obj_t * s_jetsSw       = NULL;
static lv_obj_t * s_jetsSld      = NULL;
static lv_obj_t * s_jetsPctLbl   = NULL;
static lv_obj_t * s_waveSw       = NULL;
static lv_obj_t * s_waveSld      = NULL;
static lv_obj_t * s_wavePctLbl   = NULL;
static lv_obj_t * s_blowerSw     = NULL;
static lv_obj_t * s_blowerSld    = NULL;
static lv_obj_t * s_blowerPctLbl = NULL;
static lv_obj_t * s_waterfallSw  = NULL;
static lv_obj_t * s_ozoneSw      = NULL;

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

static void on_toggle_changed(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    lv_obj_t *sw = lv_event_get_target(e);
    bool on = lv_obj_has_state(sw, LV_STATE_CHECKED);

    switch (id) {
        case 1: g_runtime.jacuzziHeaterOn    = on; break;
        case 2: g_runtime.jacuzziJetsOn      = on; break;
        case 3: g_runtime.jacuzziWaveOn      = on; break;
        case 4: g_runtime.jacuzziBlowerOn    = on; break;
        case 5: g_runtime.jacuzziWaterfallOn = on; break;
        case 6: g_runtime.jacuzziOzoneOn     = on; break;
        default: break;
    }
    ui_jacuzziScreen_refresh();
}

static void on_slider_changed(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    lv_obj_t *sld = lv_event_get_target(e);
    uint8_t val = (uint8_t)lv_slider_get_value(sld);

    switch (id) {
        case 2:
            g_runtime.jacuzziJetsPct = val;
            g_runtime.jacuzziJetsOn  = (val > 0);
            break;
        case 3:
            g_runtime.jacuzziWavePct = val;
            g_runtime.jacuzziWaveOn  = (val > 0);
            break;
        case 4:
            g_runtime.jacuzziBlowerPct = val;
            g_runtime.jacuzziBlowerOn  = (val > 0);
            break;
        default: break;
    }
    ui_jacuzziScreen_refresh();
}

static void add_slider_card(lv_obj_t *body, const char *title, lv_color_t col,
                            int id, lv_obj_t **out_sw, lv_obj_t **out_sld, lv_obj_t **out_pct) {
    lv_obj_t *card = ui_create_card(body, col, 74);

    lv_obj_t *lbl = lv_label_create(card);
    lv_label_set_text(lbl, title);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *pctLbl = lv_label_create(card);
    lv_label_set_text(pctLbl, "0%");
    lv_obj_set_style_text_font(pctLbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(pctLbl, col, LV_PART_MAIN);
    lv_obj_align(pctLbl, LV_ALIGN_TOP_RIGHT, -58, 0);
    *out_pct = pctLbl;

    lv_obj_t *sw = lv_switch_create(card);
    lv_obj_set_size(sw, 46, 24);
    lv_obj_align(sw, LV_ALIGN_TOP_RIGHT, 0, -2);
    lv_obj_set_style_bg_color(sw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw, col, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(sw);
    lv_obj_add_event_cb(sw, on_toggle_changed, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)id);
    *out_sw = sw;

    lv_obj_t *sld = lv_slider_create(card);
    lv_obj_set_size(sld, lv_pct(96), 12);
    lv_obj_align(sld, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_slider_set_range(sld, 0, 100);
    lv_obj_set_style_bg_color(sld, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sld, col, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sld, UI_COL_WHITE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(sld, 4, LV_PART_KNOB);
    ui_make_touch_friendly(sld);
    lv_obj_add_event_cb(sld, on_slider_changed, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)id);
    *out_sld = sld;
}

static void add_toggle_card(lv_obj_t *body, const char *title, const char *sub,
                            lv_color_t col, int id, lv_obj_t **out_sw) {
    lv_obj_t *card = ui_create_card(body, col, 52);

    lv_obj_t *lbl = lv_label_create(card);
    lv_label_set_text(lbl, title);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *slbl = lv_label_create(card);
    lv_label_set_text(slbl, sub);
    lv_obj_set_style_text_font(slbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(slbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(slbl, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    lv_obj_t *sw = lv_switch_create(card);
    lv_obj_set_size(sw, 50, 26);
    lv_obj_align(sw, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(sw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw, col, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(sw);
    lv_obj_add_event_cb(sw, on_toggle_changed, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)id);
    *out_sw = sw;
}

void ui_jacuzziScreen_screen_init(void) {
    ui_jacuzziScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_jacuzziScreen);

    ui_create_topbar(ui_jacuzziScreen, "JACUZZI", true, on_back,
                     NULL, &s_wifiLbl, &s_timeLbl);

    lv_obj_t *body = ui_create_scroll_body(ui_jacuzziScreen);

    // Code-drawn Jacuzzi Header Banner
    lv_obj_t *banner = ui_create_card(body, UI_COL_CYAN, 48);
    lv_obj_t *gfx = lv_obj_create(banner);
    lv_obj_remove_style_all(gfx);
    lv_obj_set_size(gfx, 30, 24);
    lv_obj_align(gfx, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_clear_flag(gfx, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    ui_draw_jacuzzi_graphic(gfx, UI_COL_CYAN);

    lv_obj_t *btitle = lv_label_create(banner);
    lv_label_set_text(btitle, "Spa & Hydrotherapy Control");
    lv_obj_set_style_text_font(btitle, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(btitle, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(btitle, LV_ALIGN_LEFT_MID, 38, 0);

    // Target Temperature + Heater Card (Large finger-friendly +/- buttons)
    lv_obj_t *tempCard = ui_create_card(body, UI_COL_CYAN, 80);
    lv_obj_t *tlbl = lv_label_create(tempCard);
    lv_label_set_text(tlbl, "Target Temp & Heater");
    lv_obj_set_style_text_font(tlbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(tlbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(tlbl, LV_ALIGN_TOP_LEFT, 0, 0);

    s_heaterSw = lv_switch_create(tempCard);
    lv_obj_set_size(s_heaterSw, 46, 24);
    lv_obj_align(s_heaterSw, LV_ALIGN_TOP_RIGHT, 0, -2);
    lv_obj_set_style_bg_color(s_heaterSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_heaterSw, UI_COL_GREEN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_heaterSw);
    lv_obj_add_event_cb(s_heaterSw, on_toggle_changed, LV_EVENT_VALUE_CHANGED, (void *)1);

    lv_obj_t *btnMinus = lv_btn_create(tempCard);
    lv_obj_set_size(btnMinus, 56, 36);
    lv_obj_align(btnMinus, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_bg_color(btnMinus, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(btnMinus, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(btnMinus, 1, LV_PART_MAIN);
    ui_make_touch_friendly(btnMinus);
    lv_obj_add_event_cb(btnMinus, on_temp_delta, LV_EVENT_CLICKED, (void *)-1);
    lv_obj_t *mLbl = lv_label_create(btnMinus);
    lv_label_set_text(mLbl, LV_SYMBOL_MINUS);
    lv_obj_center(mLbl);

    s_tempLbl = lv_label_create(tempCard);
    lv_label_set_text(s_tempLbl, "39.0\xC2\xB0" "C");
    lv_obj_set_style_text_font(s_tempLbl, &lv_font_montserrat_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_tempLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(s_tempLbl, LV_ALIGN_BOTTOM_MID, 0, -4);

    lv_obj_t *btnPlus = lv_btn_create(tempCard);
    lv_obj_set_size(btnPlus, 56, 36);
    lv_obj_align(btnPlus, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(btnPlus, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(btnPlus, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(btnPlus, 1, LV_PART_MAIN);
    ui_make_touch_friendly(btnPlus);
    lv_obj_add_event_cb(btnPlus, on_temp_delta, LV_EVENT_CLICKED, (void *)1);
    lv_obj_t *pLbl = lv_label_create(btnPlus);
    lv_label_set_text(pLbl, LV_SYMBOL_PLUS);
    lv_obj_center(pLbl);

    // 0-100% Intensity Sliders (Serial PWM/VFD/Relay ready)
    add_slider_card(body, "Hydro Jets Speed", UI_COL_CYAN, 2, &s_jetsSw, &s_jetsSld, &s_jetsPctLbl);
    add_slider_card(body, "Wave Creation Mode", UI_COL_AMBER, 3, &s_waveSw, &s_waveSld, &s_wavePctLbl);
    add_slider_card(body, "Air Blower / Bubbles", UI_COL_CYAN, 4, &s_blowerSw, &s_blowerSld, &s_blowerPctLbl);

    add_toggle_card(body, "Waterfall & Neck Jets", "Upper cascade valve", UI_COL_CYAN, 5, &s_waterfallSw);
    add_toggle_card(body, "Ozone Sanitizer", "Automated spa disinfection", UI_COL_GREEN, 6, &s_ozoneSw);

    ui_jacuzziScreen_refresh();
}

void ui_jacuzziScreen_refresh(void) {
    if (!ui_jacuzziScreen) return;
    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_timeLbl) {
        char dt[32];
        hw_get_formatted_datetime(dt, sizeof(dt));
        lv_label_set_text(s_timeLbl, dt);
    }
    if (s_tempLbl) {
        char buf[24];
        snprintf(buf, sizeof(buf), "%.1f%s",
                 app_display_temp(g_runtime.jacuzziTargetTempC), app_temp_unit_str());
        lv_label_set_text(s_tempLbl, buf);
    }

    if (s_heaterSw)    { if (g_runtime.jacuzziHeaterOn)    lv_obj_add_state(s_heaterSw, LV_STATE_CHECKED);    else lv_obj_clear_state(s_heaterSw, LV_STATE_CHECKED); }
    if (s_jetsSw)      { if (g_runtime.jacuzziJetsOn)      lv_obj_add_state(s_jetsSw, LV_STATE_CHECKED);      else lv_obj_clear_state(s_jetsSw, LV_STATE_CHECKED); }
    if (s_waveSw)      { if (g_runtime.jacuzziWaveOn)      lv_obj_add_state(s_waveSw, LV_STATE_CHECKED);      else lv_obj_clear_state(s_waveSw, LV_STATE_CHECKED); }
    if (s_blowerSw)    { if (g_runtime.jacuzziBlowerOn)    lv_obj_add_state(s_blowerSw, LV_STATE_CHECKED);    else lv_obj_clear_state(s_blowerSw, LV_STATE_CHECKED); }
    if (s_waterfallSw) { if (g_runtime.jacuzziWaterfallOn) lv_obj_add_state(s_waterfallSw, LV_STATE_CHECKED); else lv_obj_clear_state(s_waterfallSw, LV_STATE_CHECKED); }
    if (s_ozoneSw)     { if (g_runtime.jacuzziOzoneOn)     lv_obj_add_state(s_ozoneSw, LV_STATE_CHECKED);     else lv_obj_clear_state(s_ozoneSw, LV_STATE_CHECKED); }

    if (s_jetsSld)   lv_slider_set_value(s_jetsSld, g_runtime.jacuzziJetsPct, LV_ANIM_OFF);
    if (s_waveSld)   lv_slider_set_value(s_waveSld, g_runtime.jacuzziWavePct, LV_ANIM_OFF);
    if (s_blowerSld) lv_slider_set_value(s_blowerSld, g_runtime.jacuzziBlowerPct, LV_ANIM_OFF);

    if (s_jetsPctLbl)   lv_label_set_text_fmt(s_jetsPctLbl, "%u%%", g_runtime.jacuzziJetsOn ? g_runtime.jacuzziJetsPct : 0);
    if (s_wavePctLbl)   lv_label_set_text_fmt(s_wavePctLbl, "%u%%", g_runtime.jacuzziWaveOn ? g_runtime.jacuzziWavePct : 0);
    if (s_blowerPctLbl) lv_label_set_text_fmt(s_blowerPctLbl, "%u%%", g_runtime.jacuzziBlowerOn ? g_runtime.jacuzziBlowerPct : 0);
}

#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_mainScreen = NULL;

static lv_obj_t * s_titleLbl    = NULL;
static lv_obj_t * s_wifiLbl     = NULL;
static lv_obj_t * s_timeLbl     = NULL;

static lv_obj_t * s_tempArc     = NULL;
static lv_obj_t * s_tempValLbl  = NULL;
static lv_obj_t * s_tempTgtLbl  = NULL;
static lv_obj_t * s_jetsDots[4] = {NULL};
static lv_obj_t * s_jetsSwitch  = NULL;
static lv_obj_t * s_lightsSwitch = NULL;
static lv_obj_t * s_launcherRow = NULL;
static lv_obj_t * s_waterLbl    = NULL;
static lv_obj_t * s_heaterLbl   = NULL;
static lv_obj_t * s_scaleLbl    = NULL;

static void on_gauge_clicked(lv_event_t *e) {
    if (g_settings.systemMode == SYS_MODE_POOL_ONLY) {
        ui_open_pool_screen();
    } else {
        ui_open_jacuzzi_screen();
    }
}

static void on_jets_switch_changed(lv_event_t *e) {
    bool checked = lv_obj_has_state(s_jetsSwitch, LV_STATE_CHECKED);
    if (g_settings.systemMode == SYS_MODE_POOL_ONLY) {
        g_runtime.poolPumpOn = checked;
        if (checked && g_runtime.poolPumpPct == 0) g_runtime.poolPumpPct = 65;
    } else {
        g_runtime.jacuzziJetsOn = checked;
        if (checked && g_runtime.jacuzziJetsPct == 0) g_runtime.jacuzziJetsPct = 50;
    }
    ui_mainScreen_refresh();
}

static void on_lights_switch_changed(lv_event_t *e) {
    g_runtime.lightsOn = lv_obj_has_state(s_lightsSwitch, LV_STATE_CHECKED);
    ui_mainScreen_refresh();
}

static void on_app_icon_clicked(lv_event_t *e) {
    uintptr_t target = (uintptr_t)lv_event_get_user_data(e);
    switch (target) {
        case 1: ui_open_jacuzzi_screen();  break;
        case 2: ui_open_pool_screen();     break;
        case 3: ui_open_sanitize_screen(); break;
        case 4: ui_open_lighting_screen(); break;
        case 5: ui_open_settings_screen(); break;
        default: break;
    }
}

static lv_obj_t * create_app_icon_btn(lv_obj_t *parent, const char *label,
                                      lv_color_t border_col, uintptr_t nav_id,
                                      int icon_kind) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 58, 48);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(btn, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_color(btn, UI_COL_CARD_ALT, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, border_col, LV_PART_MAIN);
    lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(btn, 8, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(btn, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(btn, 2, LV_PART_MAIN);
    ui_make_touch_friendly(btn);
    lv_obj_add_event_cb(btn, on_app_icon_clicked, LV_EVENT_CLICKED, (void *)nav_id);

    // Icon graphic/symbol at top
    lv_obj_t *iconSlot = lv_obj_create(btn);
    lv_obj_remove_style_all(iconSlot);
    lv_obj_set_size(iconSlot, 28, 22);
    lv_obj_align(iconSlot, LV_ALIGN_TOP_MID, 0, 3);
    lv_obj_clear_flag(iconSlot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    if (icon_kind == 1) {
        ui_draw_jacuzzi_graphic(iconSlot, UI_COL_CYAN);
    } else if (icon_kind == 2) {
        ui_draw_pool_graphic(iconSlot, UI_COL_CYAN);
    } else if (icon_kind == 3) {
        ui_draw_sanitize_graphic(iconSlot, UI_COL_GREEN);
    } else if (icon_kind == 4) {
        ui_draw_bulb_graphic(iconSlot, UI_COL_AMBER);
    } else {
        lv_obj_t *sym = lv_label_create(iconSlot);
        lv_label_set_text(sym, LV_SYMBOL_SETTINGS);
        lv_obj_set_style_text_font(sym, &lv_font_montserrat_16, LV_PART_MAIN);
        lv_obj_set_style_text_color(sym, UI_COL_WHITE, LV_PART_MAIN);
        lv_obj_center(sym);
    }

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, label);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -2);

    return btn;
}

void ui_mainScreen_rebuild_icons(void) {
    if (!s_launcherRow) return;
    lv_obj_clean(s_launcherRow);

    if (g_settings.systemMode == SYS_MODE_JACUZZI_ONLY || g_settings.systemMode == SYS_MODE_BOTH) {
        create_app_icon_btn(s_launcherRow, "Jacuzzi", UI_COL_CYAN, 1, 1);
    }
    if (g_settings.systemMode == SYS_MODE_POOL_ONLY || g_settings.systemMode == SYS_MODE_BOTH) {
        create_app_icon_btn(s_launcherRow, "Pool", UI_COL_CYAN, 2, 2);
    }
    if (g_settings.scaleMode == SCALE_COMMERCIAL) {
        create_app_icon_btn(s_launcherRow, "Sanitize", UI_COL_GREEN, 3, 3);
    }
    create_app_icon_btn(s_launcherRow, "Lights", UI_COL_AMBER, 4, 4);
    create_app_icon_btn(s_launcherRow, "Settings", UI_COL_MUTED, 5, 5);
}

void ui_mainScreen_screen_init(void) {
    ui_mainScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_mainScreen);

    // 1. Persistent Top Status Bar
    ui_create_topbar(ui_mainScreen, g_settings.facilityName, false, NULL,
                     &s_titleLbl, &s_wifiLbl, &s_timeLbl);

    // 2. Left: Circular Temperature Arc Gauge (matching reference photo)
    lv_obj_t *gaugeTouch = lv_obj_create(ui_mainScreen);
    lv_obj_remove_style_all(gaugeTouch);
    lv_obj_set_size(gaugeTouch, 138, 134);
    lv_obj_set_pos(gaugeTouch, 6, 30);
    lv_obj_add_flag(gaugeTouch, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(gaugeTouch, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(gaugeTouch, on_gauge_clicked, LV_EVENT_CLICKED, NULL);

    s_tempArc = lv_arc_create(gaugeTouch);
    lv_obj_set_size(s_tempArc, 128, 128);
    lv_obj_center(s_tempArc);
    lv_arc_set_rotation(s_tempArc, 135);
    lv_arc_set_bg_angles(s_tempArc, 0, 270);
    lv_arc_set_range(s_tempArc, 15, 45);
    lv_arc_set_value(s_tempArc, 38);
    lv_obj_clear_flag(s_tempArc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(s_tempArc, 9, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_tempArc, 9, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_tempArc, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_tempArc, UI_COL_CYAN, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(s_tempArc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(s_tempArc, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_tempArc, UI_COL_WHITE, LV_PART_KNOB);
    lv_obj_set_style_border_color(s_tempArc, UI_COL_CYAN, LV_PART_KNOB);
    lv_obj_set_style_border_width(s_tempArc, 2, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_tempArc, 2, LV_PART_KNOB);

    lv_obj_t *curLbl = lv_label_create(gaugeTouch);
    lv_label_set_text(curLbl, "Current Temp");
    lv_obj_set_style_text_font(curLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(curLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(curLbl, LV_ALIGN_CENTER, 0, -28);

    s_tempValLbl = lv_label_create(gaugeTouch);
    lv_label_set_text(s_tempValLbl, "38.5\xC2\xB0" "C");
    lv_obj_set_style_text_font(s_tempValLbl, &lv_font_montserrat_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_tempValLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(s_tempValLbl, LV_ALIGN_CENTER, 0, -4);

    // Code-drawn heat waves under temperature
    ui_draw_heat_icon(gaugeTouch, 59, 80);

    s_tempTgtLbl = lv_label_create(gaugeTouch);
    lv_label_set_text(s_tempTgtLbl, "Target: 39.0\xC2\xB0" "C");
    lv_obj_set_style_text_font(s_tempTgtLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_tempTgtLbl, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(s_tempTgtLbl, LV_ALIGN_BOTTOM_MID, 0, -4);

    // 3. Right Top Card: JETS (Cyan border)
    lv_obj_t *jetsCard = lv_obj_create(ui_mainScreen);
    lv_obj_set_size(jetsCard, 166, 62);
    lv_obj_set_pos(jetsCard, 148, 32);
    lv_obj_clear_flag(jetsCard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(jetsCard, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(jetsCard, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(jetsCard, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(jetsCard, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_all(jetsCard, 8, LV_PART_MAIN);

    lv_obj_t *jetsLbl = lv_label_create(jetsCard);
    lv_label_set_text(jetsLbl, "JETS");
    lv_obj_set_style_text_font(jetsLbl, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(jetsLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(jetsLbl, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *lhLbl = lv_label_create(jetsCard);
    lv_label_set_text(lhLbl, "LOW/HIGH");
    lv_obj_set_style_text_font(lhLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(lhLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(lhLbl, LV_ALIGN_BOTTOM_LEFT, 0, -2);

    // 4-dot level indicator
    for (int i = 0; i < 4; i++) {
        s_jetsDots[i] = lv_obj_create(jetsCard);
        lv_obj_set_size(s_jetsDots[i], 7, 7);
        lv_obj_set_pos(s_jetsDots[i], 64 + i * 11, 34);
        lv_obj_clear_flag(s_jetsDots[i], LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(s_jetsDots[i], LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_border_width(s_jetsDots[i], 0, LV_PART_MAIN);
        lv_obj_set_style_bg_color(s_jetsDots[i], UI_COL_TRACK, LV_PART_MAIN);
    }

    s_jetsSwitch = lv_switch_create(jetsCard);
    lv_obj_set_size(s_jetsSwitch, 48, 26);
    lv_obj_align(s_jetsSwitch, LV_ALIGN_TOP_RIGHT, 0, -2);
    lv_obj_set_style_bg_color(s_jetsSwitch, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_jetsSwitch, UI_COL_CYAN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_jetsSwitch);
    lv_obj_add_event_cb(s_jetsSwitch, on_jets_switch_changed, LV_EVENT_VALUE_CHANGED, NULL);

    // 4. Right Bottom Card: LIGHTS (Amber border)
    lv_obj_t *lightsCard = lv_obj_create(ui_mainScreen);
    lv_obj_set_size(lightsCard, 166, 62);
    lv_obj_set_pos(lightsCard, 148, 100);
    lv_obj_clear_flag(lightsCard, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(lightsCard, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(lightsCard, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(lightsCard, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(lightsCard, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_all(lightsCard, 8, LV_PART_MAIN);

    lv_obj_t *bulbSlot = lv_obj_create(lightsCard);
    lv_obj_remove_style_all(bulbSlot);
    lv_obj_set_size(bulbSlot, 24, 24);
    lv_obj_align(bulbSlot, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_clear_flag(bulbSlot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    ui_draw_bulb_graphic(bulbSlot, UI_COL_AMBER);

    lv_obj_t *lgtLbl = lv_label_create(lightsCard);
    lv_label_set_text(lgtLbl, "LIGHTS");
    lv_obj_set_style_text_font(lgtLbl, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(lgtLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(lgtLbl, LV_ALIGN_LEFT_MID, 26, 0);

    s_lightsSwitch = lv_switch_create(lightsCard);
    lv_obj_set_size(s_lightsSwitch, 48, 26);
    lv_obj_align(s_lightsSwitch, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(s_lightsSwitch, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_lightsSwitch, UI_COL_AMBER, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_lightsSwitch);
    lv_obj_add_event_cb(s_lightsSwitch, on_lights_switch_changed, LV_EVENT_VALUE_CHANGED, NULL);

    // 5. Bottom App-Icon Launcher Row (Full-screen navigation icons)
    s_launcherRow = lv_obj_create(ui_mainScreen);
    lv_obj_remove_style_all(s_launcherRow);
    lv_obj_set_size(s_launcherRow, 312, 52);
    lv_obj_set_pos(s_launcherRow, 4, 166);
    lv_obj_set_flex_flow(s_launcherRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_launcherRow, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scroll_dir(s_launcherRow, LV_DIR_HOR);
    ui_mainScreen_rebuild_icons();

    // 6. Footer Status Strip
    lv_obj_t *footer = lv_obj_create(ui_mainScreen);
    lv_obj_set_size(footer, 320, 20);
    lv_obj_set_pos(footer, 0, 220);
    lv_obj_clear_flag(footer, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(footer, UI_COL_TOPBAR_BG, LV_PART_MAIN);
    lv_obj_set_style_border_width(footer, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(footer, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
    lv_obj_set_style_border_color(footer, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_radius(footer, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(footer, 0, LV_PART_MAIN);

    s_waterLbl = lv_label_create(footer);
    lv_label_set_text(s_waterLbl, "Water: Normal");
    lv_obj_set_style_text_font(s_waterLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_waterLbl, UI_COL_GREEN, LV_PART_MAIN);
    lv_obj_align(s_waterLbl, LV_ALIGN_LEFT_MID, 8, 0);

    s_heaterLbl = lv_label_create(footer);
    lv_label_set_text(s_heaterLbl, "Heater: ON");
    lv_obj_set_style_text_font(s_heaterLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_heaterLbl, UI_COL_GREEN, LV_PART_MAIN);
    lv_obj_align(s_heaterLbl, LV_ALIGN_CENTER, 0, 0);

    s_scaleLbl = lv_label_create(footer);
    lv_label_set_text(s_scaleLbl, "Villa");
    lv_obj_set_style_text_font(s_scaleLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_scaleLbl, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(s_scaleLbl, LV_ALIGN_RIGHT_MID, -8, 0);

    ui_mainScreen_refresh();
}

void ui_mainScreen_refresh(void) {
    if (!ui_mainScreen) return;

    // Topbar
    if (s_titleLbl) lv_label_set_text(s_titleLbl, g_settings.facilityName);
    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_timeLbl) {
        char dtBuf[32];
        hw_get_formatted_datetime(dtBuf, sizeof(dtBuf));
        lv_label_set_text(s_timeLbl, dtBuf);
    }

    // Active system summary (Jacuzzi or Pool)
    bool poolMode = (g_settings.systemMode == SYS_MODE_POOL_ONLY);
    float curC = poolMode ? g_runtime.poolCurrentTempC : g_runtime.jacuzziCurrentTempC;
    float tgtC = poolMode ? g_runtime.poolTargetTempC  : g_runtime.jacuzziTargetTempC;
    bool heaterOn = poolMode ? g_runtime.poolHeaterOn  : g_runtime.jacuzziHeaterOn;
    bool jetsOn = poolMode ? g_runtime.poolPumpOn      : g_runtime.jacuzziJetsOn;
    uint8_t jetsPct = poolMode ? g_runtime.poolPumpPct : g_runtime.jacuzziJetsPct;

    if (s_tempArc) {
        lv_arc_set_value(s_tempArc, (int16_t)curC);
    }
    if (s_tempValLbl) {
        char buf[24];
        snprintf(buf, sizeof(buf), "%.1f%s", app_display_temp(curC), app_temp_unit_str());
        lv_label_set_text(s_tempValLbl, buf);
    }
    if (s_tempTgtLbl) {
        char buf[28];
        snprintf(buf, sizeof(buf), "Target: %.1f%s", app_display_temp(tgtC), app_temp_unit_str());
        lv_label_set_text(s_tempTgtLbl, buf);
    }

    // Jets switch & 4-dot level indicator
    if (s_jetsSwitch) {
        if (jetsOn) lv_obj_add_state(s_jetsSwitch, LV_STATE_CHECKED);
        else        lv_obj_clear_state(s_jetsSwitch, LV_STATE_CHECKED);
    }
    int litDots = jetsOn ? ((jetsPct + 24) / 25) : 0;
    for (int i = 0; i < 4; i++) {
        if (s_jetsDots[i]) {
            lv_obj_set_style_bg_color(s_jetsDots[i],
                (i < litDots) ? UI_COL_CYAN : UI_COL_TRACK, LV_PART_MAIN);
        }
    }

    // Lights switch
    if (s_lightsSwitch) {
        if (g_runtime.lightsOn) lv_obj_add_state(s_lightsSwitch, LV_STATE_CHECKED);
        else                    lv_obj_clear_state(s_lightsSwitch, LV_STATE_CHECKED);
    }

    // Footer
    if (s_waterLbl) {
        lv_label_set_text(s_waterLbl, g_runtime.waterLevelNormal ? "Water: Normal" : "Water: LOW");
        lv_obj_set_style_text_color(s_waterLbl,
            g_runtime.waterLevelNormal ? UI_COL_GREEN : UI_COL_RED, LV_PART_MAIN);
    }
    if (s_heaterLbl) {
        lv_label_set_text(s_heaterLbl, heaterOn ? "Heater: ON" : "Heater: OFF");
        lv_obj_set_style_text_color(s_heaterLbl,
            heaterOn ? UI_COL_GREEN : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_scaleLbl) {
        lv_label_set_text(s_scaleLbl,
            g_settings.scaleMode == SCALE_COMMERCIAL ? "Commercial" : "Villa");
        lv_obj_set_style_text_color(s_scaleLbl,
            g_settings.scaleMode == SCALE_COMMERCIAL ? UI_COL_AMBER : UI_COL_CYAN, LV_PART_MAIN);
    }
}

void ui_mainScreen_screen_destroy(void) {
    if (ui_mainScreen) lv_obj_del(ui_mainScreen);
    ui_mainScreen = NULL;
}

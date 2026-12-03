#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_sanitizeScreen = NULL;

static lv_obj_t * s_wifiLbl      = NULL;
static lv_obj_t * s_timeLbl      = NULL;
static lv_obj_t * s_chemLbl      = NULL;
static lv_obj_t * s_chlorSw      = NULL;
static lv_obj_t * s_chlorSld     = NULL;
static lv_obj_t * s_chlorPctLbl  = NULL;
static lv_obj_t * s_uvOzoneSw    = NULL;
static lv_obj_t * s_backwashSw   = NULL;

static void on_back(lv_event_t *e) {
    ui_open_main_screen();
}

static void on_toggle(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
    if (id == 1) g_runtime.sanitizerBoostOn = on;
    if (id == 2) g_runtime.uvOzoneOn        = on;
    if (id == 3) g_runtime.backwashOn       = on;
    ui_sanitizeScreen_refresh();
}

static void on_chlor_slider(lv_event_t *e) {
    g_runtime.chlorinatorPct = (uint8_t)lv_slider_get_value(lv_event_get_target(e));
    ui_sanitizeScreen_refresh();
}

void ui_sanitizeScreen_screen_init(void) {
    ui_sanitizeScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_sanitizeScreen);

    ui_create_sub_topbar(ui_sanitizeScreen, "SANITIZER", true, on_back,
                         NULL, &s_timeLbl, &s_wifiLbl);

    lv_obj_t *body = ui_create_scroll_body(ui_sanitizeScreen, 28);

    // Water chemistry status card
    lv_obj_t *chemCard = ui_create_card(body, UI_COL_GREEN_BRIGHT, 54);
    lv_obj_t *gfx = lv_obj_create(chemCard);
    lv_obj_remove_style_all(gfx);
    lv_obj_set_size(gfx, 24, 24);
    lv_obj_align(gfx, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_clear_flag(gfx, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    ui_draw_tile_sanitize(gfx);

    s_chemLbl = lv_label_create(chemCard);
    lv_label_set_text(s_chemLbl, "pH: 7.3   ORP: 710 mV   Water: Normal");
    lv_obj_set_style_text_font(s_chemLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_chemLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(s_chemLbl, LV_ALIGN_LEFT_MID, 32, 0);

    // Chlorinator Output & Shock Boost
    lv_obj_t *chlorCard = ui_create_card(body, UI_COL_GREEN, 76);
    lv_obj_t *clbl = lv_label_create(chlorCard);
    lv_label_set_text(clbl, "Salt Chlorinator / Boost");
    lv_obj_set_style_text_font(clbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(clbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(clbl, LV_ALIGN_TOP_LEFT, 0, 0);

    s_chlorPctLbl = lv_label_create(chlorCard);
    lv_label_set_text(s_chlorPctLbl, "45%");
    lv_obj_set_style_text_font(s_chlorPctLbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_chlorPctLbl, UI_COL_GREEN, LV_PART_MAIN);
    lv_obj_align(s_chlorPctLbl, LV_ALIGN_TOP_RIGHT, -58, 0);

    s_chlorSw = lv_switch_create(chlorCard);
    lv_obj_set_size(s_chlorSw, 46, 24);
    lv_obj_align(s_chlorSw, LV_ALIGN_TOP_RIGHT, 0, -2);
    lv_obj_set_style_bg_color(s_chlorSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_chlorSw, UI_COL_GREEN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_chlorSw);
    lv_obj_add_event_cb(s_chlorSw, on_toggle, LV_EVENT_VALUE_CHANGED, (void *)1);

    s_chlorSld = lv_slider_create(chlorCard);
    lv_obj_set_size(s_chlorSld, lv_pct(96), 12);
    lv_obj_align(s_chlorSld, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_slider_set_range(s_chlorSld, 0, 100);
    lv_obj_set_style_bg_color(s_chlorSld, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_chlorSld, UI_COL_GREEN, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_chlorSld, UI_COL_WHITE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_chlorSld, 4, LV_PART_KNOB);
    ui_make_touch_friendly(s_chlorSld);
    lv_obj_add_event_cb(s_chlorSld, on_chlor_slider, LV_EVENT_VALUE_CHANGED, NULL);

    // UV / Ozone Card
    lv_obj_t *uvCard = ui_create_card(body, UI_COL_CYAN, 52);
    lv_obj_t *ulbl = lv_label_create(uvCard);
    lv_label_set_text(ulbl, "UV & Commercial Ozone");
    lv_obj_set_style_text_font(ulbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(ulbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(ulbl, LV_ALIGN_LEFT_MID, 0, 0);

    s_uvOzoneSw = lv_switch_create(uvCard);
    lv_obj_set_size(s_uvOzoneSw, 50, 26);
    lv_obj_align(s_uvOzoneSw, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(s_uvOzoneSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_uvOzoneSw, UI_COL_CYAN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_uvOzoneSw);
    lv_obj_add_event_cb(s_uvOzoneSw, on_toggle, LV_EVENT_VALUE_CHANGED, (void *)2);

    // Backwash Card
    lv_obj_t *bwCard = ui_create_card(body, UI_COL_AMBER, 52);
    lv_obj_t *blbl = lv_label_create(bwCard);
    lv_label_set_text(blbl, "Filter Backwash Cycle");
    lv_obj_set_style_text_font(blbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(blbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(blbl, LV_ALIGN_LEFT_MID, 0, 0);

    s_backwashSw = lv_switch_create(bwCard);
    lv_obj_set_size(s_backwashSw, 50, 26);
    lv_obj_align(s_backwashSw, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(s_backwashSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_backwashSw, UI_COL_AMBER, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_backwashSw);
    lv_obj_add_event_cb(s_backwashSw, on_toggle, LV_EVENT_VALUE_CHANGED, (void *)3);

    ui_sanitizeScreen_refresh();
}

void ui_sanitizeScreen_refresh(void) {
    if (!ui_sanitizeScreen) return;
    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_timeLbl) {
        char dt[24], b[44];
        hw_get_formatted_datetime(dt, sizeof(dt));
        snprintf(b, sizeof(b), "%s | %.1f%s", dt,
                 app_display_temp(g_runtime.poolCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_timeLbl, b);
    }
    if (s_chemLbl) {
        char buf[64];
        snprintf(buf, sizeof(buf), "pH: %.1f   ORP: %u mV   %s",
                 g_runtime.phValue, g_runtime.orpMv,
                 g_runtime.waterLevelNormal ? "Normal" : "LOW");
        lv_label_set_text(s_chemLbl, buf);
    }
    if (s_chlorSw)    { if (g_runtime.sanitizerBoostOn) lv_obj_add_state(s_chlorSw, LV_STATE_CHECKED);    else lv_obj_clear_state(s_chlorSw, LV_STATE_CHECKED); }
    if (s_uvOzoneSw)  { if (g_runtime.uvOzoneOn)        lv_obj_add_state(s_uvOzoneSw, LV_STATE_CHECKED);  else lv_obj_clear_state(s_uvOzoneSw, LV_STATE_CHECKED); }
    if (s_backwashSw) { if (g_runtime.backwashOn)       lv_obj_add_state(s_backwashSw, LV_STATE_CHECKED); else lv_obj_clear_state(s_backwashSw, LV_STATE_CHECKED); }

    if (s_chlorSld) lv_slider_set_value(s_chlorSld, g_runtime.chlorinatorPct, LV_ANIM_OFF);
    if (s_chlorPctLbl) lv_label_set_text_fmt(s_chlorPctLbl, "%u%%", g_runtime.chlorinatorPct);
}

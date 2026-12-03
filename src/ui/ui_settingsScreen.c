#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>
#include <string.h>

lv_obj_t * ui_settingsScreen = NULL;

static lv_obj_t * s_wifiLbl         = NULL;
static lv_obj_t * s_timeLbl         = NULL;
static lv_obj_t * s_wifiStatusLbl   = NULL;
static lv_obj_t * s_autoDimSw       = NULL;
static lv_obj_t * s_briSld          = NULL;
static lv_obj_t * s_briLbl          = NULL;
static lv_obj_t * s_facValLbl       = NULL;
static lv_obj_t * s_hostValLbl      = NULL;
static lv_obj_t * s_unitSw          = NULL;
static lv_obj_t * s_time12Sw        = NULL;
static lv_obj_t * s_licStatusLbl    = NULL;
static lv_obj_t * s_licBar          = NULL;

static lv_obj_t * s_modeBtns[3]     = {NULL};
static lv_obj_t * s_scaleBtns[2]    = {NULL};

// Modals & Overlays
static lv_obj_t * s_wifiModal       = NULL;
static lv_obj_t * s_wifiList        = NULL;
static lv_obj_t * s_wifiScanLbl     = NULL;

static lv_obj_t * s_kbModal         = NULL;
static lv_obj_t * s_kbTitle         = NULL;
static lv_obj_t * s_kbTa            = NULL;
static lv_obj_t * s_kb              = NULL;
static int        s_kbMode          = 0; // 1=wifi pass, 2=facility name, 3=hostname
static char       s_selectedSsid[33] = {0};

static lv_obj_t * s_calScreen       = NULL;
static lv_obj_t * s_calPrompt       = NULL;
static lv_obj_t * s_calTarget       = NULL;
static int        s_calStep         = 0;
static bool       s_calWaitRelease  = false;
static uint16_t   s_calPtsX[4]      = {0};
static uint16_t   s_calPtsY[4]      = {0};
static lv_timer_t * s_calTimer      = NULL;

static void on_back(lv_event_t *e) {
    ui_open_main_screen();
}

// ---------------- Keyboard Overlay ----------------
static void close_kb_modal(void) {
    if (s_kbModal) {
        lv_obj_del(s_kbModal);
        s_kbModal = NULL;
        s_kbTa = NULL;
        s_kb = NULL;
    }
}

static void on_kb_event(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_READY) {
        const char *txt = lv_textarea_get_text(s_kbTa);
        if (s_kbMode == 1) {
            strlcpy(g_settings.wifiSsid, s_selectedSsid, sizeof(g_settings.wifiSsid));
            strlcpy(g_settings.wifiPass, txt, sizeof(g_settings.wifiPass));
            app_settings_save();
            hw_connect_wifi(g_settings.wifiSsid, g_settings.wifiPass);
            if (s_wifiModal) {
                lv_obj_del(s_wifiModal);
                s_wifiModal = NULL;
                s_wifiList = NULL;
            }
        } else if (s_kbMode == 2 && strlen(txt) > 0) {
            strlcpy(g_settings.facilityName, txt, sizeof(g_settings.facilityName));
            app_settings_save();
        } else if (s_kbMode == 3 && strlen(txt) > 0) {
            strlcpy(g_settings.hostname, txt, sizeof(g_settings.hostname));
            app_settings_save();
            hw_apply_hostname_and_ntp();
        }
        close_kb_modal();
        ui_settingsScreen_refresh();
        ui_mainScreen_refresh();
    } else if (code == LV_EVENT_CANCEL) {
        close_kb_modal();
    }
}

static void open_kb_modal(int mode, const char *title, const char *initial, bool pwd) {
    close_kb_modal();
    s_kbMode = mode;

    s_kbModal = lv_obj_create(ui_settingsScreen);
    lv_obj_set_size(s_kbModal, 320, 240);
    lv_obj_set_pos(s_kbModal, 0, 0);
    lv_obj_clear_flag(s_kbModal, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_kbModal, UI_COL_BG_DARK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_kbModal, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_kbModal, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_kbModal, 4, LV_PART_MAIN);

    s_kbTitle = lv_label_create(s_kbModal);
    lv_label_set_text(s_kbTitle, title);
    lv_obj_set_style_text_font(s_kbTitle, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_kbTitle, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(s_kbTitle, LV_ALIGN_TOP_LEFT, 6, 4);

    s_kbTa = lv_textarea_create(s_kbModal);
    lv_obj_set_size(s_kbTa, 308, 36);
    lv_obj_align(s_kbTa, LV_ALIGN_TOP_MID, 0, 24);
    lv_textarea_set_one_line(s_kbTa, true);
    lv_textarea_set_password_mode(s_kbTa, pwd);
    lv_textarea_set_text(s_kbTa, initial ? initial : "");
    lv_obj_set_style_bg_color(s_kbTa, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_kbTa, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_style_border_color(s_kbTa, UI_COL_CYAN, LV_PART_MAIN);

    s_kb = lv_keyboard_create(s_kbModal);
    lv_obj_set_size(s_kb, 320, 170);
    lv_obj_align(s_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_textarea(s_kb, s_kbTa);
    lv_obj_add_event_cb(s_kb, on_kb_event, LV_EVENT_ALL, NULL);
}

// ---------------- Wi-Fi Scan Modal ----------------
static void on_ssid_selected(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    strlcpy(s_selectedSsid, g_runtime.wifiFoundSsids[idx], sizeof(s_selectedSsid));

    if (g_runtime.wifiFoundOpen[idx]) {
        strlcpy(g_settings.wifiSsid, s_selectedSsid, sizeof(g_settings.wifiSsid));
        g_settings.wifiPass[0] = '\0';
        app_settings_save();
        hw_connect_wifi(g_settings.wifiSsid, "");
        lv_obj_del(s_wifiModal);
        s_wifiModal = NULL;
        s_wifiList = NULL;
        ui_settingsScreen_refresh();
    } else {
        char hdr[48];
        snprintf(hdr, sizeof(hdr), "Password for %s", s_selectedSsid);
        open_kb_modal(1, hdr, "", true);
    }
}

static void on_close_wifi_modal(lv_event_t *e) {
    if (s_wifiModal) {
        lv_obj_del(s_wifiModal);
        s_wifiModal = NULL;
        s_wifiList = NULL;
        s_wifiScanLbl = NULL;
    }
}

static void on_rescan_wifi(lv_event_t *e) {
    if (s_wifiScanLbl) lv_label_set_text(s_wifiScanLbl, "Scanning...");
    if (s_wifiList) lv_obj_clean(s_wifiList);
    hw_request_wifi_scan();
}

static void on_open_wifi_scan(lv_event_t *e) {
    if (s_wifiModal) return;

    s_wifiModal = lv_obj_create(ui_settingsScreen);
    lv_obj_set_size(s_wifiModal, 320, 240);
    lv_obj_set_pos(s_wifiModal, 0, 0);
    lv_obj_clear_flag(s_wifiModal, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_wifiModal, UI_COL_BG_DARK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_wifiModal, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_wifiModal, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_wifiModal, 6, LV_PART_MAIN);

    s_wifiScanLbl = lv_label_create(s_wifiModal);
    lv_label_set_text(s_wifiScanLbl, "Scanning Wi-Fi...");
    lv_obj_set_style_text_font(s_wifiScanLbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_wifiScanLbl, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(s_wifiScanLbl, LV_ALIGN_TOP_LEFT, 4, 6);

    lv_obj_t *reBtn = lv_btn_create(s_wifiModal);
    lv_obj_set_size(reBtn, 68, 28);
    lv_obj_align(reBtn, LV_ALIGN_TOP_RIGHT, -68, 2);
    lv_obj_set_style_bg_color(reBtn, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(reBtn, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(reBtn, 1, LV_PART_MAIN);
    ui_make_touch_friendly(reBtn);
    lv_obj_add_event_cb(reBtn, on_rescan_wifi, LV_EVENT_CLICKED, NULL);
    lv_obj_t *rl = lv_label_create(reBtn);
    lv_label_set_text(rl, "Scan");
    lv_obj_center(rl);

    lv_obj_t *clBtn = lv_btn_create(s_wifiModal);
    lv_obj_set_size(clBtn, 62, 28);
    lv_obj_align(clBtn, LV_ALIGN_TOP_RIGHT, 0, 2);
    lv_obj_set_style_bg_color(clBtn, UI_COL_RED_DARK, LV_PART_MAIN);
    lv_obj_set_style_border_color(clBtn, UI_COL_RED, LV_PART_MAIN);
    lv_obj_set_style_border_width(clBtn, 1, LV_PART_MAIN);
    ui_make_touch_friendly(clBtn);
    lv_obj_add_event_cb(clBtn, on_close_wifi_modal, LV_EVENT_CLICKED, NULL);
    lv_obj_t *cl = lv_label_create(clBtn);
    lv_label_set_text(cl, "Close");
    lv_obj_center(cl);

    s_wifiList = lv_list_create(s_wifiModal);
    lv_obj_set_size(s_wifiList, 308, 194);
    lv_obj_align(s_wifiList, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(s_wifiList, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(s_wifiList, UI_COL_TRACK, LV_PART_MAIN);

    hw_request_wifi_scan();
}

// ---------------- 4-Corner Touch Calibration ----------------
static void update_cal_target_pos(void) {
    const lv_coord_t cx[4] = {20, 300, 300, 20};
    const lv_coord_t cy[4] = {20, 20, 220, 220};
    const char *names[4] = {"Top-Left", "Top-Right", "Bottom-Right", "Bottom-Left"};

    if (s_calTarget) {
        lv_obj_set_pos(s_calTarget, cx[s_calStep] - 12, cy[s_calStep] - 12);
    }
    if (s_calPrompt) {
        lv_label_set_text_fmt(s_calPrompt, "Tap %s Crosshair (%d/4)", names[s_calStep], s_calStep + 1);
    }
}

static void cal_poll_timer(lv_timer_t *t) {
    uint16_t rx = 0, ry = 0;
    bool pressed = false;
    hw_get_raw_touch(&rx, &ry, &pressed);

    if (s_calWaitRelease) {
        if (!pressed) s_calWaitRelease = false;
        return;
    }

    if (pressed && rx > 0 && ry > 0) {
        s_calPtsX[s_calStep] = rx;
        s_calPtsY[s_calStep] = ry;
        s_calStep++;
        s_calWaitRelease = true;

        if (s_calStep >= 4) {
            // Compute linear mapping from 20..300 (320px) & 20..220 (240px)
            uint16_t leftX  = (s_calPtsX[0] + s_calPtsX[3]) / 2;
            uint16_t rightX = (s_calPtsX[1] + s_calPtsX[2]) / 2;
            uint16_t topY   = (s_calPtsY[0] + s_calPtsY[1]) / 2;
            uint16_t botY   = (s_calPtsY[2] + s_calPtsY[3]) / 2;

            // Extrapolate from margin (20px inset) to 0..320 / 0..240
            int32_t spanX = (int32_t)rightX - (int32_t)leftX;
            int32_t spanY = (int32_t)botY - (int32_t)topY;
            int32_t padX  = (spanX * 20) / 280;
            int32_t padY  = (spanY * 20) / 200;

            g_settings.touchXMin = (uint16_t)LV_CLAMP(50, leftX - padX, 4050);
            g_settings.touchXMax = (uint16_t)LV_CLAMP(50, rightX + padX, 4050);
            g_settings.touchYMin = (uint16_t)LV_CLAMP(50, topY - padY, 4050);
            g_settings.touchYMax = (uint16_t)LV_CLAMP(50, botY + padY, 4050);
            app_settings_save();

            g_runtime.calibratingTouch = false;
            lv_timer_del(s_calTimer);
            s_calTimer = NULL;
            lv_obj_del(s_calScreen);
            s_calScreen = NULL;
        } else {
            update_cal_target_pos();
        }
    }
}

static void on_start_calibration(lv_event_t *e) {
    if (s_calScreen) return;
    g_runtime.calibratingTouch = true;
    s_calStep = 0;
    s_calWaitRelease = true;

    s_calScreen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(s_calScreen, 320, 240);
    lv_obj_set_pos(s_calScreen, 0, 0);
    lv_obj_clear_flag(s_calScreen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_calScreen, UI_COL_BG_DARK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_calScreen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_calScreen, 0, LV_PART_MAIN);

    s_calPrompt = lv_label_create(s_calScreen);
    lv_obj_set_style_text_font(s_calPrompt, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_calPrompt, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_center(s_calPrompt);

    s_calTarget = lv_obj_create(s_calScreen);
    lv_obj_set_size(s_calTarget, 24, 24);
    lv_obj_clear_flag(s_calTarget, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(s_calTarget, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(s_calTarget, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_calTarget, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(s_calTarget, LV_RADIUS_CIRCLE, LV_PART_MAIN);

    lv_obj_t *dot = lv_obj_create(s_calTarget);
    lv_obj_set_size(dot, 6, 6);
    lv_obj_center(dot);
    lv_obj_set_style_bg_color(dot, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(dot, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, LV_PART_MAIN);

    update_cal_target_pos();
    s_calTimer = lv_timer_create(cal_poll_timer, 40, NULL);
}

// ---------------- Standard Setting Callbacks ----------------
static void on_auto_dim_changed(lv_event_t *e) {
    g_settings.autoDimming = lv_obj_has_state(s_autoDimSw, LV_STATE_CHECKED);
    app_settings_save();
    ui_settingsScreen_refresh();
}

static void on_bri_changed(lv_event_t *e) {
    g_settings.manualBrightness = (uint8_t)lv_slider_get_value(s_briSld);
    g_settings.autoDimming = false;
    app_settings_save();
    ui_settingsScreen_refresh();
}

static void on_edit_facility(lv_event_t *e) {
    open_kb_modal(2, "Facility Name", g_settings.facilityName, false);
}

static void on_edit_hostname(lv_event_t *e) {
    open_kb_modal(3, "Device Hostname", g_settings.hostname, false);
}

static void on_unit_changed(lv_event_t *e) {
    g_settings.useFahrenheit = lv_obj_has_state(s_unitSw, LV_STATE_CHECKED);
    app_settings_save();
    ui_mainScreen_refresh();
}

static void on_time12_changed(lv_event_t *e) {
    g_settings.use12Hour = lv_obj_has_state(s_time12Sw, LV_STATE_CHECKED);
    app_settings_save();
    ui_settingsScreen_refresh();
    ui_mainScreen_refresh();
}

static void on_fetch_license(lv_event_t *e) {
    hw_request_license_fetch();
    ui_settingsScreen_refresh();
}

static void on_sys_mode_btn(lv_event_t *e) {
    g_settings.systemMode = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    app_settings_save();
    ui_mainScreen_rebuild_icons();
    ui_mainScreen_refresh();
    ui_settingsScreen_refresh();
}

static void on_scale_btn(lv_event_t *e) {
    g_settings.scaleMode = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    app_settings_save();
    ui_mainScreen_rebuild_icons();
    ui_mainScreen_refresh();
    ui_settingsScreen_refresh();
}

static lv_obj_t * create_section_title(lv_obj_t *body, const char *txt, lv_color_t col) {
    lv_obj_t *lbl = lv_label_create(body);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, col, LV_PART_MAIN);
    return lbl;
}

void ui_settingsScreen_screen_init(void) {
    ui_settingsScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_settingsScreen);

    ui_create_topbar(ui_settingsScreen, "SETTINGS", true, on_back,
                     NULL, &s_wifiLbl, &s_timeLbl);

    lv_obj_t *body = ui_create_scroll_body(ui_settingsScreen);

    // 1. WI-FI NETWORK
    create_section_title(body, "WI-FI & NETWORK", UI_COL_CYAN);
    lv_obj_t *wifiCard = ui_create_card(body, UI_COL_CYAN, 62);
    s_wifiStatusLbl = lv_label_create(wifiCard);
    lv_label_set_text(s_wifiStatusLbl, "Not Connected");
    lv_obj_set_style_text_font(s_wifiStatusLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_wifiStatusLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_width(s_wifiStatusLbl, 185);
    lv_label_set_long_mode(s_wifiStatusLbl, LV_LABEL_LONG_CLIP);
    lv_obj_align(s_wifiStatusLbl, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *scanBtn = lv_btn_create(wifiCard);
    lv_obj_set_size(scanBtn, 92, 36);
    lv_obj_align(scanBtn, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(scanBtn, UI_COL_CYAN_DARK, LV_PART_MAIN);
    lv_obj_set_style_border_color(scanBtn, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(scanBtn, 1, LV_PART_MAIN);
    ui_make_touch_friendly(scanBtn);
    lv_obj_add_event_cb(scanBtn, on_open_wifi_scan, LV_EVENT_CLICKED, NULL);
    lv_obj_t *sl = lv_label_create(scanBtn);
    lv_label_set_text(sl, LV_SYMBOL_WIFI " Scan");
    lv_obj_center(sl);

    // 2. DISPLAY & TOUCH
    create_section_title(body, "DISPLAY & TOUCH", UI_COL_CYAN);
    lv_obj_t *dispCard = ui_create_card(body, UI_COL_CYAN, 126);

    lv_obj_t *adLbl = lv_label_create(dispCard);
    lv_label_set_text(adLbl, "Auto-Dimming (LDR)");
    lv_obj_set_style_text_font(adLbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(adLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(adLbl, LV_ALIGN_TOP_LEFT, 0, 2);

    s_autoDimSw = lv_switch_create(dispCard);
    lv_obj_set_size(s_autoDimSw, 48, 24);
    lv_obj_align(s_autoDimSw, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(s_autoDimSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_autoDimSw, UI_COL_CYAN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_autoDimSw);
    lv_obj_add_event_cb(s_autoDimSw, on_auto_dim_changed, LV_EVENT_VALUE_CHANGED, NULL);

    s_briLbl = lv_label_create(dispCard);
    lv_label_set_text(s_briLbl, "Manual Brightness: 85%");
    lv_obj_set_style_text_font(s_briLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_briLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(s_briLbl, LV_ALIGN_TOP_LEFT, 0, 34);

    s_briSld = lv_slider_create(dispCard);
    lv_obj_set_size(s_briSld, lv_pct(96), 12);
    lv_obj_align(s_briSld, LV_ALIGN_TOP_MID, 0, 56);
    lv_slider_set_range(s_briSld, 10, 100);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_CYAN, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_WHITE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_briSld, 4, LV_PART_KNOB);
    ui_make_touch_friendly(s_briSld);
    lv_obj_add_event_cb(s_briSld, on_bri_changed, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *calBtn = lv_btn_create(dispCard);
    lv_obj_set_size(calBtn, lv_pct(100), 34);
    lv_obj_align(calBtn, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(calBtn, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(calBtn, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(calBtn, 1, LV_PART_MAIN);
    ui_make_touch_friendly(calBtn);
    lv_obj_add_event_cb(calBtn, on_start_calibration, LV_EVENT_CLICKED, NULL);
    lv_obj_t *clbl = lv_label_create(calBtn);
    lv_label_set_text(clbl, "4-Corner Touch Calibration");
    lv_obj_set_style_text_color(clbl, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_center(clbl);

    // 3. FACILITY & REGIONAL
    create_section_title(body, "FACILITY & REGIONAL", UI_COL_CYAN);
    lv_obj_t *genCard = ui_create_card(body, UI_COL_TRACK, 146);

    lv_obj_t *facBtn = lv_btn_create(genCard);
    lv_obj_set_size(facBtn, lv_pct(100), 34);
    lv_obj_align(facBtn, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(facBtn, UI_COL_CARD_ALT, LV_PART_MAIN);
    ui_make_touch_friendly(facBtn);
    lv_obj_add_event_cb(facBtn, on_edit_facility, LV_EVENT_CLICKED, NULL);
    s_facValLbl = lv_label_create(facBtn);
    lv_obj_set_style_text_font(s_facValLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align(s_facValLbl, LV_ALIGN_LEFT_MID, 6, 0);

    lv_obj_t *hostBtn = lv_btn_create(genCard);
    lv_obj_set_size(hostBtn, lv_pct(100), 34);
    lv_obj_align(hostBtn, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_set_style_bg_color(hostBtn, UI_COL_CARD_ALT, LV_PART_MAIN);
    ui_make_touch_friendly(hostBtn);
    lv_obj_add_event_cb(hostBtn, on_edit_hostname, LV_EVENT_CLICKED, NULL);
    s_hostValLbl = lv_label_create(hostBtn);
    lv_obj_set_style_text_font(s_hostValLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align(s_hostValLbl, LV_ALIGN_LEFT_MID, 6, 0);

    lv_obj_t *ulbl = lv_label_create(genCard);
    lv_label_set_text(ulbl, "Temp Unit (\xC2\xB0" "F)");
    lv_obj_set_style_text_font(ulbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(ulbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(ulbl, LV_ALIGN_BOTTOM_LEFT, 0, -26);

    s_unitSw = lv_switch_create(genCard);
    lv_obj_set_size(s_unitSw, 46, 22);
    lv_obj_align(s_unitSw, LV_ALIGN_BOTTOM_LEFT, 100, -22);
    ui_make_touch_friendly(s_unitSw);
    lv_obj_add_event_cb(s_unitSw, on_unit_changed, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *tlbl = lv_label_create(genCard);
    lv_label_set_text(tlbl, "12h Clock");
    lv_obj_set_style_text_font(tlbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(tlbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(tlbl, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    s_time12Sw = lv_switch_create(genCard);
    lv_obj_set_size(s_time12Sw, 46, 22);
    lv_obj_align(s_time12Sw, LV_ALIGN_BOTTOM_LEFT, 100, 2);
    ui_make_touch_friendly(s_time12Sw);
    lv_obj_add_event_cb(s_time12Sw, on_time12_changed, LV_EVENT_VALUE_CHANGED, NULL);

    // 4. LICENSING & DEVICE SERIAL
    create_section_title(body, "LICENSING & SERIAL", UI_COL_AMBER);
    lv_obj_t *licCard = ui_create_card(body, UI_COL_AMBER, 104);

    lv_obj_t *snLbl = lv_label_create(licCard);
    lv_label_set_text_fmt(snLbl, "Serial (MAC): %s", g_runtime.serialNumber);
    lv_obj_set_style_text_font(snLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(snLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(snLbl, LV_ALIGN_TOP_LEFT, 0, 0);

    s_licStatusLbl = lv_label_create(licCard);
    lv_label_set_text(s_licStatusLbl, "Status: Trial");
    lv_obj_set_style_text_font(s_licStatusLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_licStatusLbl, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_align(s_licStatusLbl, LV_ALIGN_TOP_LEFT, 0, 20);

    s_licBar = lv_bar_create(licCard);
    lv_obj_set_size(s_licBar, 170, 12);
    lv_obj_align(s_licBar, LV_ALIGN_BOTTOM_LEFT, 0, -8);
    lv_bar_set_range(s_licBar, 0, 100);
    lv_obj_set_style_bg_color(s_licBar, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_licBar, UI_COL_AMBER, LV_PART_INDICATOR);

    lv_obj_t *fetchBtn = lv_btn_create(licCard);
    lv_obj_set_size(fetchBtn, 102, 36);
    lv_obj_align(fetchBtn, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(fetchBtn, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(fetchBtn, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(fetchBtn, 1, LV_PART_MAIN);
    ui_make_touch_friendly(fetchBtn);
    lv_obj_add_event_cb(fetchBtn, on_fetch_license, LV_EVENT_CLICKED, NULL);
    lv_obj_t *fl = lv_label_create(fetchBtn);
    lv_label_set_text(fl, "Fetch License");
    lv_obj_set_style_text_font(fl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_center(fl);

    // 5. ADVANCED (RED SECTION - Installer / System Configuration)
    create_section_title(body, "ADVANCED (INSTALLER / SYSTEM)", UI_COL_RED);
    lv_obj_t *advCard = ui_create_card(body, UI_COL_RED, 118);
    lv_obj_set_style_bg_color(advCard, UI_COL_RED_DARK, LV_PART_MAIN);

    lv_obj_t *mHdr = lv_label_create(advCard);
    lv_label_set_text(mHdr, "Enabled Systems (NVS):");
    lv_obj_set_style_text_font(mHdr, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(mHdr, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(mHdr, LV_ALIGN_TOP_LEFT, 0, 0);

    const char *mNames[3] = {"Jacuzzi", "Pool", "Both"};
    for (int i = 0; i < 3; i++) {
        s_modeBtns[i] = lv_btn_create(advCard);
        lv_obj_set_size(s_modeBtns[i], 90, 32);
        lv_obj_set_pos(s_modeBtns[i], i * 96, 20);
        lv_obj_set_style_border_color(s_modeBtns[i], UI_COL_RED, LV_PART_MAIN);
        lv_obj_set_style_border_width(s_modeBtns[i], 1, LV_PART_MAIN);
        ui_make_touch_friendly(s_modeBtns[i]);
        lv_obj_add_event_cb(s_modeBtns[i], on_sys_mode_btn, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        lv_obj_t *l = lv_label_create(s_modeBtns[i]);
        lv_label_set_text(l, mNames[i]);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_12, LV_PART_MAIN);
        lv_obj_center(l);
    }

    lv_obj_t *sHdr = lv_label_create(advCard);
    lv_label_set_text(sHdr, "Installation Scale:");
    lv_obj_set_style_text_font(sHdr, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(sHdr, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(sHdr, 0, 56);

    const char *sNames[2] = {"Villa / Home", "Commercial / Club"};
    for (int i = 0; i < 2; i++) {
        s_scaleBtns[i] = lv_btn_create(advCard);
        lv_obj_set_size(s_scaleBtns[i], 138, 30);
        lv_obj_set_pos(s_scaleBtns[i], i * 144, 72);
        lv_obj_set_style_border_color(s_scaleBtns[i], UI_COL_RED, LV_PART_MAIN);
        lv_obj_set_style_border_width(s_scaleBtns[i], 1, LV_PART_MAIN);
        ui_make_touch_friendly(s_scaleBtns[i]);
        lv_obj_add_event_cb(s_scaleBtns[i], on_scale_btn, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        lv_obj_t *l = lv_label_create(s_scaleBtns[i]);
        lv_label_set_text(l, sNames[i]);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_12, LV_PART_MAIN);
        lv_obj_center(l);
    }

    // 6. ABOUT ALI LABS INDUSTRIES LLC
    create_section_title(body, "ABOUT", UI_COL_CYAN);
    lv_obj_t *aboutCard = ui_create_card(body, UI_COL_CYAN, 114);
    lv_obj_t *aboutTxt = lv_label_create(aboutCard);
    lv_label_set_text_fmt(aboutTxt,
        "Ali Labs Industries LLC\n"
        "Egyptian Company  |  Est. 2010\n"
        "Cairo, Nasr City, Makram Ebeid\n"
        "Website: alilabs.net\n"
        "FW v%s  |  SN: %s",
        FW_VERSION_STR, g_runtime.serialNumber);
    lv_obj_set_style_text_font(aboutTxt, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(aboutTxt, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(aboutTxt, LV_ALIGN_TOP_LEFT, 0, 0);

    ui_settingsScreen_refresh();
}

void ui_settingsScreen_refresh(void) {
    if (!ui_settingsScreen) return;

    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_timeLbl) {
        char dt[32];
        hw_get_formatted_datetime(dt, sizeof(dt));
        lv_label_set_text(s_timeLbl, dt);
    }

    if (s_wifiStatusLbl) {
        if (g_runtime.wifiConnected) {
            lv_label_set_text_fmt(s_wifiStatusLbl, "SSID: %s\nIP: %s (%ddBm)",
                                  g_settings.wifiSsid, g_runtime.wifiIp, g_runtime.wifiRssi);
        } else if (strlen(g_settings.wifiSsid) > 0) {
            lv_label_set_text_fmt(s_wifiStatusLbl, "Saved: %s\nConnecting...", g_settings.wifiSsid);
        } else {
            lv_label_set_text(s_wifiStatusLbl, "Wi-Fi: Not Configured\nTap Scan to connect");
        }
    }

    // Populate Wi-Fi scan list when scan completes
    if (s_wifiModal && s_wifiList && g_runtime.wifiScanDone) {
        g_runtime.wifiScanDone = false;
        lv_obj_clean(s_wifiList);
        if (s_wifiScanLbl) {
            lv_label_set_text_fmt(s_wifiScanLbl, "Found %d networks", g_runtime.wifiScanCount);
        }
        for (int i = 0; i < g_runtime.wifiScanCount; i++) {
            char rowTxt[56];
            snprintf(rowTxt, sizeof(rowTxt), "%s (%d dBm) %s",
                     g_runtime.wifiFoundSsids[i], g_runtime.wifiFoundRssi[i],
                     g_runtime.wifiFoundOpen[i] ? "" : "[Lock]");
            lv_obj_t *btn = lv_list_add_btn(s_wifiList, LV_SYMBOL_WIFI, rowTxt);
            lv_obj_set_height(btn, 38);
            lv_obj_set_style_bg_color(btn, UI_COL_CARD_ALT, LV_PART_MAIN);
            lv_obj_set_style_text_color(btn, UI_COL_WHITE, LV_PART_MAIN);
            lv_obj_add_event_cb(btn, on_ssid_selected, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        }
    }

    if (s_autoDimSw) {
        if (g_settings.autoDimming) lv_obj_add_state(s_autoDimSw, LV_STATE_CHECKED);
        else                        lv_obj_clear_state(s_autoDimSw, LV_STATE_CHECKED);
    }
    if (s_briSld) lv_slider_set_value(s_briSld, g_settings.manualBrightness, LV_ANIM_OFF);
    if (s_briLbl) {
        if (g_settings.autoDimming) {
            lv_label_set_text_fmt(s_briLbl, "Auto Brightness: %u%% (LDR:%u)",
                                  g_runtime.activeBrightness, g_runtime.ldrRaw);
        } else {
            lv_label_set_text_fmt(s_briLbl, "Manual Brightness: %u%%", g_settings.manualBrightness);
        }
    }

    if (s_facValLbl)  lv_label_set_text_fmt(s_facValLbl, "Facility: %s  (Edit)", g_settings.facilityName);
    if (s_hostValLbl) lv_label_set_text_fmt(s_hostValLbl, "Hostname: %s  (Edit)", g_settings.hostname);

    if (s_unitSw) {
        if (g_settings.useFahrenheit) lv_obj_add_state(s_unitSw, LV_STATE_CHECKED);
        else                          lv_obj_clear_state(s_unitSw, LV_STATE_CHECKED);
    }
    if (s_time12Sw) {
        if (g_settings.use12Hour) lv_obj_add_state(s_time12Sw, LV_STATE_CHECKED);
        else                      lv_obj_clear_state(s_time12Sw, LV_STATE_CHECKED);
    }

    if (s_licStatusLbl) {
        lv_label_set_text_fmt(s_licStatusLbl, "Status: %s", g_runtime.licenseStatusMsg);
    }
    if (s_licBar) {
        lv_bar_set_value(s_licBar, g_runtime.licenseFetchProgress, LV_ANIM_OFF);
    }

    for (int i = 0; i < 3; i++) {
        if (s_modeBtns[i]) {
            lv_obj_set_style_bg_color(s_modeBtns[i],
                (g_settings.systemMode == i) ? UI_COL_RED : UI_COL_CARD_BG, LV_PART_MAIN);
        }
    }
    for (int i = 0; i < 2; i++) {
        if (s_scaleBtns[i]) {
            lv_obj_set_style_bg_color(s_scaleBtns[i],
                (g_settings.scaleMode == i) ? UI_COL_RED : UI_COL_CARD_BG, LV_PART_MAIN);
        }
    }
}

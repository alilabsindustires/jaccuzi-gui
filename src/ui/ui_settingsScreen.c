#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>
#include <string.h>

lv_obj_t * ui_settingsScreen = NULL;

// Topbar & Hub
static lv_obj_t * s_hdrLbl    = NULL;
static lv_obj_t * s_wifiLbl   = NULL;
static lv_obj_t * s_ttLbl     = NULL;
static lv_obj_t * s_hubGrid   = NULL;
static lv_obj_t * s_subPage   = NULL;
static int        s_activeSub = 0; // 0=Hub, 1=Connections, 2=IO, 3=System, 4=Display, 5=Schedules, 6=Advanced

// Sub-page live refs
static lv_obj_t * s_wifiStatusLbl = NULL;
static lv_obj_t * s_hostValLbl    = NULL;
static lv_obj_t * s_facValLbl     = NULL;
static lv_obj_t * s_licStatusLbl  = NULL;
static lv_obj_t * s_licBar        = NULL;
static lv_obj_t * s_autoDimSw     = NULL;
static lv_obj_t * s_briSld        = NULL;
static lv_obj_t * s_briLbl        = NULL;
static lv_obj_t * s_unitSw        = NULL;
static lv_obj_t * s_time12Sw      = NULL;
static lv_obj_t * s_timeLiveLbl   = NULL;
static lv_obj_t * s_modeBtns[3]   = {NULL};
static lv_obj_t * s_scaleBtns[2]  = {NULL};

// Wi-Fi Scan Modal
static lv_obj_t * s_wifiModal     = NULL;
static lv_obj_t * s_wifiList      = NULL;
static lv_obj_t * s_wifiScanLbl   = NULL;

// On-screen Keyboard Modal
static lv_obj_t * s_kbModal       = NULL;
static lv_obj_t * s_kbTa          = NULL;
static int        s_kbMode        = 0; // 1=wifi pass, 2=facility, 3=hostname
static char       s_selectedSsid[33] = {0};

// 4-Corner Calibration Overlay
static lv_obj_t * s_calScreen     = NULL;
static lv_obj_t * s_calPrompt     = NULL;
static lv_obj_t * s_calTarget     = NULL;
static int        s_calStep       = 0;
static bool       s_calWaitRel    = false;
static uint16_t   s_calPtsX[4]    = {0};
static uint16_t   s_calPtsY[4]    = {0};
static lv_timer_t * s_calTimer    = NULL;

static void open_subpage(int sub_id);

static void clear_subpage_refs(void) {
    s_wifiStatusLbl = NULL;
    s_hostValLbl    = NULL;
    s_facValLbl     = NULL;
    s_licStatusLbl  = NULL;
    s_licBar        = NULL;
    s_autoDimSw     = NULL;
    s_briSld        = NULL;
    s_briLbl        = NULL;
    s_unitSw        = NULL;
    s_time12Sw      = NULL;
    s_timeLiveLbl   = NULL;
    for (int i = 0; i < 3; i++) s_modeBtns[i]  = NULL;
    for (int i = 0; i < 2; i++) s_scaleBtns[i] = NULL;
}

static void on_back(lv_event_t *e) {
    if (s_activeSub != 0) {
        s_activeSub = 0;
        clear_subpage_refs();
        if (s_subPage) { lv_obj_del(s_subPage); s_subPage = NULL; }
        if (s_hubGrid) lv_obj_clear_flag(s_hubGrid, LV_OBJ_FLAG_HIDDEN);
        if (s_hdrLbl)  lv_label_set_text(s_hdrLbl, "SETTINGS");
    } else {
        ui_open_main_screen();
    }
}

// ---------------- Keyboard Overlay ----------------
static void close_kb_modal(void) {
    if (s_kbModal) {
        lv_obj_del(s_kbModal);
        s_kbModal = NULL;
        s_kbTa    = NULL;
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
            if (s_wifiModal) { lv_obj_del(s_wifiModal); s_wifiModal = NULL; s_wifiList = NULL; }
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

    lv_obj_t *t = lv_label_create(s_kbModal);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(t, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(t, LV_ALIGN_TOP_LEFT, 6, 4);

    s_kbTa = lv_textarea_create(s_kbModal);
    lv_obj_set_size(s_kbTa, 308, 36);
    lv_obj_align(s_kbTa, LV_ALIGN_TOP_MID, 0, 24);
    lv_textarea_set_one_line(s_kbTa, true);
    lv_textarea_set_password_mode(s_kbTa, pwd);
    lv_textarea_set_text(s_kbTa, initial ? initial : "");
    lv_obj_set_style_bg_color(s_kbTa, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_kbTa, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_style_border_color(s_kbTa, UI_COL_CYAN, LV_PART_MAIN);

    lv_obj_t *kb = lv_keyboard_create(s_kbModal);
    lv_obj_set_size(kb, 320, 170);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_textarea(kb, s_kbTa);
    lv_obj_add_event_cb(kb, on_kb_event, LV_EVENT_ALL, NULL);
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
        s_wifiList  = NULL;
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
        s_wifiModal = NULL; s_wifiList = NULL; s_wifiScanLbl = NULL;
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
    lv_obj_t *rl = lv_label_create(reBtn); lv_label_set_text(rl, "Scan"); lv_obj_center(rl);

    lv_obj_t *clBtn = lv_btn_create(s_wifiModal);
    lv_obj_set_size(clBtn, 62, 28);
    lv_obj_align(clBtn, LV_ALIGN_TOP_RIGHT, 0, 2);
    lv_obj_set_style_bg_color(clBtn, UI_COL_RED_DARK, LV_PART_MAIN);
    lv_obj_set_style_border_color(clBtn, UI_COL_RED, LV_PART_MAIN);
    lv_obj_set_style_border_width(clBtn, 1, LV_PART_MAIN);
    ui_make_touch_friendly(clBtn);
    lv_obj_add_event_cb(clBtn, on_close_wifi_modal, LV_EVENT_CLICKED, NULL);
    lv_obj_t *cl = lv_label_create(clBtn); lv_label_set_text(cl, "Close"); lv_obj_center(cl);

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

    if (s_calTarget) lv_obj_set_pos(s_calTarget, cx[s_calStep] - 12, cy[s_calStep] - 12);
    if (s_calPrompt) lv_label_set_text_fmt(s_calPrompt, "Tap %s Crosshair (%d/4)", names[s_calStep], s_calStep + 1);
}

static void cal_poll_timer(lv_timer_t *t) {
    uint16_t rx = 0, ry = 0;
    bool pressed = false;
    hw_get_raw_touch(&rx, &ry, &pressed);

    if (s_calWaitRel) {
        if (!pressed) s_calWaitRel = false;
        return;
    }

    if (pressed && rx > 0 && ry > 0) {
        s_calPtsX[s_calStep] = rx;
        s_calPtsY[s_calStep] = ry;
        s_calStep++;
        s_calWaitRel = true;

        if (s_calStep >= 4) {
            int32_t leftX  = (s_calPtsX[0] + s_calPtsX[3]) / 2;
            int32_t rightX = (s_calPtsX[1] + s_calPtsX[2]) / 2;
            int32_t topY   = (s_calPtsY[0] + s_calPtsY[1]) / 2;
            int32_t botY   = (s_calPtsY[2] + s_calPtsY[3]) / 2;

            // Works automatically even if X or Y is inverted (rightX < leftX)
            int32_t padX = ((rightX - leftX) * 20) / 280;
            int32_t padY = ((botY - topY) * 20) / 200;

            g_settings.touchXMin = (uint16_t)LV_CLAMP(0, leftX - padX, 4095);
            g_settings.touchXMax = (uint16_t)LV_CLAMP(0, rightX + padX, 4095);
            g_settings.touchYMin = (uint16_t)LV_CLAMP(0, topY - padY, 4095);
            g_settings.touchYMax = (uint16_t)LV_CLAMP(0, botY + padY, 4095);
            app_settings_save();

            g_runtime.calibratingTouch = false;
            lv_timer_del(s_calTimer); s_calTimer = NULL;
            lv_obj_del(s_calScreen);  s_calScreen = NULL;
        } else {
            update_cal_target_pos();
        }
    }
}

static void on_start_calibration(lv_event_t *e) {
    if (s_calScreen) return;
    g_runtime.calibratingTouch = true;
    s_calStep = 0;
    s_calWaitRel = true;

    s_calScreen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(s_calScreen, 320, 240);
    lv_obj_set_pos(s_calScreen, 0, 0);
    lv_obj_clear_flag(s_calScreen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_calScreen, UI_COL_BG_DARK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_calScreen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_calScreen, 0, LV_PART_MAIN);

    s_calPrompt = lv_label_create(s_calScreen);
    lv_obj_set_style_text_font(s_calPrompt, &lv_font_montserrat_14, LV_PART_MAIN);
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

// ---------------- Setting Action Callbacks ----------------
static void on_edit_hostname(lv_event_t *e) { open_kb_modal(3, "Device Hostname", g_settings.hostname, false); }
static void on_edit_facility(lv_event_t *e) { open_kb_modal(2, "Facility Name", g_settings.facilityName, false); }
static void on_fetch_license(lv_event_t *e) { hw_request_license_fetch(); ui_settingsScreen_refresh(); }

static void on_auto_dim(lv_event_t *e) {
    g_settings.autoDimming = lv_obj_has_state(s_autoDimSw, LV_STATE_CHECKED);
    app_settings_save();
    ui_settingsScreen_refresh();
}
static void on_bri_sld(lv_event_t *e) {
    g_settings.manualBrightness = (uint8_t)lv_slider_get_value(s_briSld);
    g_settings.autoDimming = false;
    app_settings_save();
    ui_settingsScreen_refresh();
}
static void on_unit_sw(lv_event_t *e) {
    g_settings.useFahrenheit = lv_obj_has_state(s_unitSw, LV_STATE_CHECKED);
    app_settings_save();
    ui_mainScreen_refresh();
}
static void on_time12_sw(lv_event_t *e) {
    g_settings.use12Hour = lv_obj_has_state(s_time12Sw, LV_STATE_CHECKED);
    app_settings_save();
    ui_settingsScreen_refresh();
}
static void on_sys_mode_btn(lv_event_t *e) {
    g_settings.systemMode = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    app_settings_save();
    ui_mainScreen_rebuild_icons();
    ui_settingsScreen_refresh();
}
static void on_scale_btn(lv_event_t *e) {
    g_settings.scaleMode = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    app_settings_save();
    ui_mainScreen_rebuild_icons();
    ui_settingsScreen_refresh();
}
static void on_reset_nvs(lv_event_t *e) {
    app_settings_reset_defaults();
    app_settings_save();
    ui_mainScreen_rebuild_icons();
    ui_settingsScreen_refresh();
}

static void on_hub_tile_clicked(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    open_subpage(id);
}

// ---------------- Sub-page Builders ----------------
static void build_connections_page(lv_obj_t *body) {
    lv_obj_t *wc = ui_create_card(body, UI_COL_CYAN, 64);
    s_wifiStatusLbl = lv_label_create(wc);
    lv_obj_set_style_text_font(s_wifiStatusLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_wifiStatusLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_width(s_wifiStatusLbl, 185);
    lv_label_set_long_mode(s_wifiStatusLbl, LV_LABEL_LONG_CLIP);
    lv_obj_align(s_wifiStatusLbl, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *sb = lv_btn_create(wc);
    lv_obj_set_size(sb, 92, 36);
    lv_obj_align(sb, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(sb, UI_COL_CYAN_DARK, LV_PART_MAIN);
    lv_obj_set_style_border_color(sb, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(sb, 1, LV_PART_MAIN);
    ui_make_touch_friendly(sb);
    lv_obj_add_event_cb(sb, on_open_wifi_scan, LV_EVENT_CLICKED, NULL);
    lv_obj_t *sl = lv_label_create(sb); lv_label_set_text(sl, LV_SYMBOL_WIFI " Scan"); lv_obj_center(sl);

    lv_obj_t *hc = ui_create_card(body, UI_COL_TRACK, 52);
    lv_obj_t *hb = lv_btn_create(hc);
    lv_obj_set_size(hb, lv_pct(100), 34);
    lv_obj_center(hb);
    lv_obj_set_style_bg_color(hb, UI_COL_CARD_ALT, LV_PART_MAIN);
    ui_make_touch_friendly(hb);
    lv_obj_add_event_cb(hb, on_edit_hostname, LV_EVENT_CLICKED, NULL);
    s_hostValLbl = lv_label_create(hb);
    lv_obj_set_style_text_font(s_hostValLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align(s_hostValLbl, LV_ALIGN_LEFT_MID, 6, 0);

    lv_obj_t *mc = ui_create_card(body, UI_COL_TRACK, 48);
    lv_obj_t *ml = lv_label_create(mc);
    lv_label_set_text_fmt(ml, "Device MAC Serial: %s", g_runtime.serialNumber);
    lv_obj_set_style_text_font(ml, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(ml, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(ml, LV_ALIGN_LEFT_MID, 0, 0);
}

static void build_io_relays_page(lv_obj_t *body) {
    lv_obj_t *c1 = ui_create_card(body, UI_COL_AMBER, 76);
    lv_obj_t *l1 = lv_label_create(c1);
    lv_label_set_text(l1,
        "Controller Serial Link: Ready (Future)\n"
        "Interface Pins: IO21 (TX/SDA) / IO22 (RX/SCL)\n"
        "Drive Output: 0-100% VFD/PWM & Relay");
    lv_obj_set_style_text_font(l1, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(l1, UI_COL_WHITE, LV_PART_MAIN);

    lv_obj_t *c2 = ui_create_card(body, UI_COL_CYAN, 74);
    lv_obj_t *l2 = lv_label_create(c2);
    lv_label_set_text_fmt(l2,
        "Active Scale: %s\n"
        "Channels: Jets (%u%%), Wave (%u%%), Pump (%u%%)\n"
        "Commercial Aux2 / Sanitizer: %s",
        g_settings.scaleMode == SCALE_COMMERCIAL ? "Commercial / Club" : "Villa / Residential",
        g_runtime.jacuzziJetsPct, g_runtime.jacuzziWavePct, g_runtime.poolPumpPct,
        g_settings.scaleMode == SCALE_COMMERCIAL ? "Exposed" : "Hidden");
    lv_obj_set_style_text_font(l2, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(l2, UI_COL_MUTED, LV_PART_MAIN);
}

static void build_system_page(lv_obj_t *body) {
    lv_obj_t *fc = ui_create_card(body, UI_COL_CYAN, 52);
    lv_obj_t *fb = lv_btn_create(fc);
    lv_obj_set_size(fb, lv_pct(100), 34);
    lv_obj_center(fb);
    lv_obj_set_style_bg_color(fb, UI_COL_CARD_ALT, LV_PART_MAIN);
    ui_make_touch_friendly(fb);
    lv_obj_add_event_cb(fb, on_edit_facility, LV_EVENT_CLICKED, NULL);
    s_facValLbl = lv_label_create(fb);
    lv_obj_set_style_text_font(s_facValLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align(s_facValLbl, LV_ALIGN_LEFT_MID, 6, 0);

    // Licensing card
    lv_obj_t *lc = ui_create_card(body, UI_COL_AMBER, 102);
    lv_obj_t *sn = lv_label_create(lc);
    lv_label_set_text_fmt(sn, "Serial (MAC): %s", g_runtime.serialNumber);
    lv_obj_set_style_text_font(sn, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(sn, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(sn, LV_ALIGN_TOP_LEFT, 0, 0);

    s_licStatusLbl = lv_label_create(lc);
    lv_obj_set_style_text_font(s_licStatusLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_licStatusLbl, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_align(s_licStatusLbl, LV_ALIGN_TOP_LEFT, 0, 20);

    s_licBar = lv_bar_create(lc);
    lv_obj_set_size(s_licBar, 168, 12);
    lv_obj_align(s_licBar, LV_ALIGN_BOTTOM_LEFT, 0, -8);
    lv_bar_set_range(s_licBar, 0, 100);
    lv_obj_set_style_bg_color(s_licBar, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_licBar, UI_COL_AMBER, LV_PART_INDICATOR);

    lv_obj_t *fbtn = lv_btn_create(lc);
    lv_obj_set_size(fbtn, 102, 34);
    lv_obj_align(fbtn, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(fbtn, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(fbtn, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(fbtn, 1, LV_PART_MAIN);
    ui_make_touch_friendly(fbtn);
    lv_obj_add_event_cb(fbtn, on_fetch_license, LV_EVENT_CLICKED, NULL);
    lv_obj_t *fl = lv_label_create(fbtn); lv_label_set_text(fl, "Fetch License");
    lv_obj_set_style_text_font(fl, &lv_font_montserrat_12, LV_PART_MAIN); lv_obj_center(fl);

    // About Ali Labs Industries LLC
    lv_obj_t *ac = ui_create_card(body, UI_COL_CYAN, 114);
    lv_obj_t *at = lv_label_create(ac);
    lv_label_set_text_fmt(at,
        "Ali Labs Industries LLC\n"
        "Egyptian Company  |  Est. 2010\n"
        "Cairo, Nasr City, Makram Ebeid\n"
        "Website: alilabs.net\n"
        "FW v%s  |  Build %s",
        FW_VERSION_STR, FW_BUILD_STR);
    lv_obj_set_style_text_font(at, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(at, UI_COL_WHITE, LV_PART_MAIN);
}

static void build_display_page(lv_obj_t *body) {
    lv_obj_t *dc = ui_create_card(body, UI_COL_AMBER, 132);

    lv_obj_t *al = lv_label_create(dc);
    lv_label_set_text(al, "Auto-Dimming (LDR IO34)");
    lv_obj_set_style_text_font(al, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(al, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(al, LV_ALIGN_TOP_LEFT, 0, 2);

    s_autoDimSw = lv_switch_create(dc);
    lv_obj_set_size(s_autoDimSw, 48, 24);
    lv_obj_align(s_autoDimSw, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(s_autoDimSw, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_autoDimSw, UI_COL_AMBER, LV_PART_INDICATOR | LV_STATE_CHECKED);
    ui_make_touch_friendly(s_autoDimSw);
    lv_obj_add_event_cb(s_autoDimSw, on_auto_dim, LV_EVENT_VALUE_CHANGED, NULL);

    s_briLbl = lv_label_create(dc);
    lv_obj_set_style_text_font(s_briLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_briLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(s_briLbl, LV_ALIGN_TOP_LEFT, 0, 36);

    s_briSld = lv_slider_create(dc);
    lv_obj_set_size(s_briSld, lv_pct(96), 12);
    lv_obj_align(s_briSld, LV_ALIGN_TOP_MID, 0, 58);
    lv_slider_set_range(s_briSld, 10, 100);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_AMBER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_briSld, UI_COL_WHITE, LV_PART_KNOB);
    ui_make_touch_friendly(s_briSld);
    lv_obj_add_event_cb(s_briSld, on_bri_sld, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *cb = lv_btn_create(dc);
    lv_obj_set_size(cb, lv_pct(100), 36);
    lv_obj_align(cb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(cb, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(cb, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(cb, 1, LV_PART_MAIN);
    ui_make_touch_friendly(cb);
    lv_obj_add_event_cb(cb, on_start_calibration, LV_EVENT_CLICKED, NULL);
    lv_obj_t *cl = lv_label_create(cb); lv_label_set_text(cl, "4-Corner Touch Calibration");
    lv_obj_set_style_text_color(cl, UI_COL_CYAN, LV_PART_MAIN); lv_obj_center(cl);

    lv_obj_t *uc = ui_create_card(body, UI_COL_TRACK, 52);
    lv_obj_t *ul = lv_label_create(uc);
    lv_label_set_text(ul, "Temperature Unit (\xC2\xB0" "C / \xC2\xB0" "F)");
    lv_obj_set_style_text_font(ul, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(ul, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(ul, LV_ALIGN_LEFT_MID, 0, 0);

    s_unitSw = lv_switch_create(uc);
    lv_obj_set_size(s_unitSw, 48, 24);
    lv_obj_align(s_unitSw, LV_ALIGN_RIGHT_MID, 0, 0);
    ui_make_touch_friendly(s_unitSw);
    lv_obj_add_event_cb(s_unitSw, on_unit_sw, LV_EVENT_VALUE_CHANGED, NULL);
}

static void build_schedules_page(lv_obj_t *body) {
    lv_obj_t *tc = ui_create_card(body, UI_COL_ORANGE, 64);
    s_timeLiveLbl = lv_label_create(tc);
    lv_obj_set_style_text_font(s_timeLiveLbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_timeLiveLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(s_timeLiveLbl, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *cc = ui_create_card(body, UI_COL_TRACK, 52);
    lv_obj_t *cl = lv_label_create(cc);
    lv_label_set_text(cl, "12-Hour Clock (AM/PM)");
    lv_obj_set_style_text_font(cl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(cl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(cl, LV_ALIGN_LEFT_MID, 0, 0);

    s_time12Sw = lv_switch_create(cc);
    lv_obj_set_size(s_time12Sw, 48, 24);
    lv_obj_align(s_time12Sw, LV_ALIGN_RIGHT_MID, 0, 0);
    ui_make_touch_friendly(s_time12Sw);
    lv_obj_add_event_cb(s_time12Sw, on_time12_sw, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *sc = ui_create_card(body, UI_COL_TRACK, 64);
    lv_obj_t *sl = lv_label_create(sc);
    lv_label_set_text(sl, "Filtration & Eco Timers\nSynced via NTP when Wi-Fi connected");
    lv_obj_set_style_text_font(sl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(sl, UI_COL_MUTED, LV_PART_MAIN);
}

static void build_advanced_page(lv_obj_t *body) {
    lv_obj_t *ac = ui_create_card(body, UI_COL_RED, 134);
    lv_obj_set_style_bg_color(ac, UI_COL_RED_DARK, LV_PART_MAIN);

    lv_obj_t *mh = lv_label_create(ac);
    lv_label_set_text(mh, "Enabled Systems (Saved in NVS):");
    lv_obj_set_style_text_font(mh, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(mh, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(mh, LV_ALIGN_TOP_LEFT, 0, 0);

    const char *mNames[3] = {"Jacuzzi", "Pool", "Both"};
    for (int i = 0; i < 3; i++) {
        s_modeBtns[i] = lv_btn_create(ac);
        lv_obj_set_size(s_modeBtns[i], 90, 34);
        lv_obj_set_pos(s_modeBtns[i], i * 96, 22);
        lv_obj_set_style_border_color(s_modeBtns[i], UI_COL_RED, LV_PART_MAIN);
        lv_obj_set_style_border_width(s_modeBtns[i], 1, LV_PART_MAIN);
        ui_make_touch_friendly(s_modeBtns[i]);
        lv_obj_add_event_cb(s_modeBtns[i], on_sys_mode_btn, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        lv_obj_t *l = lv_label_create(s_modeBtns[i]); lv_label_set_text(l, mNames[i]);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_12, LV_PART_MAIN); lv_obj_center(l);
    }

    lv_obj_t *sh = lv_label_create(ac);
    lv_label_set_text(sh, "Installation Scale:");
    lv_obj_set_style_text_font(sh, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(sh, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_pos(sh, 0, 64);

    const char *sNames[2] = {"Villa / Home", "Commercial / Club"};
    for (int i = 0; i < 2; i++) {
        s_scaleBtns[i] = lv_btn_create(ac);
        lv_obj_set_size(s_scaleBtns[i], 138, 34);
        lv_obj_set_pos(s_scaleBtns[i], i * 144, 82);
        lv_obj_set_style_border_color(s_scaleBtns[i], UI_COL_RED, LV_PART_MAIN);
        lv_obj_set_style_border_width(s_scaleBtns[i], 1, LV_PART_MAIN);
        ui_make_touch_friendly(s_scaleBtns[i]);
        lv_obj_add_event_cb(s_scaleBtns[i], on_scale_btn, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        lv_obj_t *l = lv_label_create(s_scaleBtns[i]); lv_label_set_text(l, sNames[i]);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_12, LV_PART_MAIN); lv_obj_center(l);
    }

    lv_obj_t *rc = ui_create_card(body, UI_COL_RED, 52);
    lv_obj_t *rb = lv_btn_create(rc);
    lv_obj_set_size(rb, lv_pct(100), 34);
    lv_obj_center(rb);
    lv_obj_set_style_bg_color(rb, UI_COL_RED_DARK, LV_PART_MAIN);
    lv_obj_set_style_border_color(rb, UI_COL_RED, LV_PART_MAIN);
    lv_obj_set_style_border_width(rb, 1, LV_PART_MAIN);
    ui_make_touch_friendly(rb);
    lv_obj_add_event_cb(rb, on_reset_nvs, LV_EVENT_CLICKED, NULL);
    lv_obj_t *rl = lv_label_create(rb); lv_label_set_text(rl, "Reset NVS Settings to Defaults");
    lv_obj_set_style_text_color(rl, UI_COL_WHITE, LV_PART_MAIN); lv_obj_center(rl);
}

static void open_subpage(int sub_id) {
    s_activeSub = sub_id;
    clear_subpage_refs();
    if (s_subPage) { lv_obj_del(s_subPage); s_subPage = NULL; }
    if (s_hubGrid) lv_obj_add_flag(s_hubGrid, LV_OBJ_FLAG_HIDDEN);

    s_subPage = ui_create_scroll_body(ui_settingsScreen, 28);

    const char *titles[7] = {"SETTINGS", "CONNECTIONS", "I/O & RELAYS", "SYSTEM", "DISPLAY & UI", "SCHEDULES", "ADVANCED"};
    if (s_hdrLbl) lv_label_set_text(s_hdrLbl, titles[sub_id]);

    switch (sub_id) {
        case 1: build_connections_page(s_subPage); break;
        case 2: build_io_relays_page(s_subPage);   break;
        case 3: build_system_page(s_subPage);      break;
        case 4: build_display_page(s_subPage);     break;
        case 5: build_schedules_page(s_subPage);   break;
        case 6: build_advanced_page(s_subPage);    break;
        default: break;
    }
    ui_settingsScreen_refresh();
}

static void create_settings_tile(lv_obj_t *parent, lv_coord_t x, lv_coord_t y,
                                 const char *title, int sub_id, lv_color_t border_col) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 92, 84);
    lv_obj_set_pos(btn, x, y);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(btn, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_color(btn, UI_COL_CARD_ALT, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, border_col, LV_PART_MAIN);
    lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(btn, 14, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(btn, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(btn, 4, LV_PART_MAIN);
    ui_make_touch_friendly(btn);
    lv_obj_add_event_cb(btn, on_hub_tile_clicked, LV_EVENT_CLICKED, (void *)(intptr_t)sub_id);

    lv_obj_t *iconSlot = lv_obj_create(btn);
    lv_obj_remove_style_all(iconSlot);
    lv_obj_set_size(iconSlot, 44, 34);
    lv_obj_align(iconSlot, LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_clear_flag(iconSlot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    if (sub_id == 1)      ui_draw_tile_connections(iconSlot);
    else if (sub_id == 2) ui_draw_tile_io_relays(iconSlot);
    else if (sub_id == 3) ui_draw_tile_system(iconSlot);
    else if (sub_id == 4) ui_draw_tile_display(iconSlot);
    else if (sub_id == 5) ui_draw_tile_schedules(iconSlot);
    else                  ui_draw_tile_advanced(iconSlot);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, title);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, (sub_id == 6) ? UI_COL_RED : UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -6);
}

void ui_settingsScreen_screen_init(void) {
    ui_settingsScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_settingsScreen);

    // Topbar matching Image 4: [< Back] [SETTINGS] ... [18:30 | 38.5C]
    ui_create_sub_topbar(ui_settingsScreen, "SETTINGS", true, on_back,
                         &s_hdrLbl, &s_ttLbl, &s_wifiLbl);

    // 3x2 Settings Hub Grid (Image 4)
    s_hubGrid = lv_obj_create(ui_settingsScreen);
    lv_obj_remove_style_all(s_hubGrid);
    lv_obj_set_size(s_hubGrid, 320, 194);
    lv_obj_set_pos(s_hubGrid, 0, 30);
    lv_obj_clear_flag(s_hubGrid, LV_OBJ_FLAG_SCROLLABLE);

    lv_color_t defCol = lv_color_hex(0x283C5C);
    create_settings_tile(s_hubGrid, 12,  8,   "CONNECTIONS",  1, defCol);
    create_settings_tile(s_hubGrid, 114, 8,   "I/O & RELAYS", 2, defCol);
    create_settings_tile(s_hubGrid, 216, 8,   "SYSTEM",       3, defCol);
    create_settings_tile(s_hubGrid, 12,  100, "DISPLAY & UI", 4, defCol);
    create_settings_tile(s_hubGrid, 114, 100, "SCHEDULES",    5, defCol);
    create_settings_tile(s_hubGrid, 216, 100, "ADVANCED",     6, UI_COL_RED);

    ui_settingsScreen_refresh();
}

void ui_settingsScreen_refresh(void) {
    if (!ui_settingsScreen) return;

    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN_BRIGHT : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_ttLbl) {
        char dt[24], b[44];
        hw_get_formatted_datetime(dt, sizeof(dt));
        snprintf(b, sizeof(b), "%s | %.1f%s", dt,
                 app_display_temp(g_runtime.jacuzziCurrentTempC), app_temp_unit_str());
        lv_label_set_text(s_ttLbl, b);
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

    // Populate Wi-Fi scan modal list when scan finishes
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

    if (s_hostValLbl) lv_label_set_text_fmt(s_hostValLbl, "Hostname: %s  (Edit)", g_settings.hostname);
    if (s_facValLbl)  lv_label_set_text_fmt(s_facValLbl, "Facility: %s  (Edit)", g_settings.facilityName);

    if (s_licStatusLbl) lv_label_set_text_fmt(s_licStatusLbl, "Status: %s", g_runtime.licenseStatusMsg);
    if (s_licBar)       lv_bar_set_value(s_licBar, g_runtime.licenseFetchProgress, LV_ANIM_OFF);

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
    if (s_unitSw) {
        if (g_settings.useFahrenheit) lv_obj_add_state(s_unitSw, LV_STATE_CHECKED);
        else                          lv_obj_clear_state(s_unitSw, LV_STATE_CHECKED);
    }
    if (s_time12Sw) {
        if (g_settings.use12Hour) lv_obj_add_state(s_time12Sw, LV_STATE_CHECKED);
        else                      lv_obj_clear_state(s_time12Sw, LV_STATE_CHECKED);
    }
    if (s_timeLiveLbl) {
        char dt[32];
        hw_get_formatted_datetime(dt, sizeof(dt));
        lv_label_set_text_fmt(s_timeLiveLbl, "Current Date/Time:\n%s", dt);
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

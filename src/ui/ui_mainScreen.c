#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"
#include <stdio.h>

lv_obj_t * ui_mainScreen = NULL;

static lv_obj_t * s_facLbl      = NULL;
static lv_obj_t * s_timeLbl     = NULL;
static lv_obj_t * s_wifiLbl     = NULL;
static lv_obj_t * s_tempLbl     = NULL;
static lv_obj_t * s_gridPager   = NULL;
static lv_obj_t * s_dots[4]     = {NULL};
static int        s_pageCount   = 1;

typedef enum {
    APP_JACUZZI = 1,
    APP_POOL,
    APP_LIGHTING,
    APP_HEATER,
    APP_JETS_PUMPS,
    APP_SETTINGS,
    APP_SANITIZE
} AppNavId;

static void on_tile_clicked(lv_event_t *e) {
    AppNavId id = (AppNavId)(uintptr_t)lv_event_get_user_data(e);
    switch (id) {
        case APP_JACUZZI:    ui_open_jacuzzi_screen();    break;
        case APP_POOL:       ui_open_pool_screen();       break;
        case APP_LIGHTING:   ui_open_lighting_screen();   break;
        case APP_HEATER:     ui_open_heater_screen();     break;
        case APP_JETS_PUMPS: ui_open_jets_pumps_screen(); break;
        case APP_SETTINGS:   ui_open_settings_screen();   break;
        case APP_SANITIZE:   ui_open_sanitize_screen();   break;
        default: break;
    }
}

static void on_pager_scroll(lv_event_t *e) {
    if (!s_gridPager) return;
    lv_coord_t sx = lv_obj_get_scroll_x(s_gridPager);
    int cur = (sx + 160) / 320;
    if (cur < 0) cur = 0;
    if (cur >= s_pageCount) cur = s_pageCount - 1;
    for (int i = 0; i < 4; i++) {
        if (s_dots[i]) {
            lv_obj_set_style_bg_color(s_dots[i],
                (i == cur) ? UI_COL_WHITE : UI_COL_TRACK, LV_PART_MAIN);
        }
    }
}

static lv_obj_t * create_home_tile(lv_obj_t *page, lv_coord_t x, lv_coord_t y,
                                   const char *label, AppNavId id) {
    lv_obj_t *btn = lv_btn_create(page);
    lv_obj_set_size(btn, 92, 84);
    lv_obj_set_pos(btn, x, y);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(btn, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_color(btn, UI_COL_CARD_ALT, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x283C5C), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(btn, 14, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(btn, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(btn, 4, LV_PART_MAIN);
    ui_make_touch_friendly(btn);
    lv_obj_add_event_cb(btn, on_tile_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)id);

    lv_obj_t *iconBox = lv_obj_create(btn);
    lv_obj_remove_style_all(iconBox);
    lv_obj_set_size(iconBox, 44, 38);
    lv_obj_align(iconBox, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_clear_flag(iconBox, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    switch (id) {
        case APP_JACUZZI:    ui_draw_tile_jacuzzi(iconBox);  break;
        case APP_POOL:       ui_draw_tile_pool(iconBox);     break;
        case APP_LIGHTING:   ui_draw_tile_lighting(iconBox); break;
        case APP_HEATER:     ui_draw_tile_heater(iconBox);   break;
        case APP_JETS_PUMPS: ui_draw_tile_pumps(iconBox);    break;
        case APP_SANITIZE:   ui_draw_tile_sanitize(iconBox); break;
        case APP_SETTINGS:   ui_draw_tile_settings(iconBox); break;
    }

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, label);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -6);

    return btn;
}

void ui_mainScreen_rebuild_icons(void) {
    if (!s_gridPager) return;
    lv_obj_clean(s_gridPager);

    struct TileDef {
        const char *name;
        AppNavId    id;
    } tiles[8];
    int count = 0;

    if (g_settings.systemMode == SYS_MODE_JACUZZI_ONLY || g_settings.systemMode == SYS_MODE_BOTH) {
        tiles[count++] = (struct TileDef){"Jacuzzi", APP_JACUZZI};
    }
    if (g_settings.systemMode == SYS_MODE_POOL_ONLY || g_settings.systemMode == SYS_MODE_BOTH) {
        tiles[count++] = (struct TileDef){"Pool", APP_POOL};
    }
    tiles[count++] = (struct TileDef){"Lighting", APP_LIGHTING};
    tiles[count++] = (struct TileDef){"Heater", APP_HEATER};
    tiles[count++] = (struct TileDef){"Jets & Pumps", APP_JETS_PUMPS};
    if (g_settings.scaleMode == SCALE_COMMERCIAL) {
        tiles[count++] = (struct TileDef){"Sanitizer", APP_SANITIZE};
    }
    tiles[count++] = (struct TileDef){"Settings", APP_SETTINGS};

    s_pageCount = (count + 5) / 6;
    for (int p = 0; p < s_pageCount; p++) {
        lv_obj_t *page = lv_obj_create(s_gridPager);
        lv_obj_remove_style_all(page);
        lv_obj_set_size(page, 320, 190);
        lv_obj_set_pos(page, p * 320, 0);
        lv_obj_clear_flag(page, LV_OBJ_FLAG_SCROLLABLE);

        for (int i = 0; i < 6; i++) {
            int idx = p * 6 + i;
            if (idx >= count) break;
            int col = i % 3;
            int row = i / 3;
            lv_coord_t x = 12 + col * 102;
            lv_coord_t y = 8 + row * 92;
            create_home_tile(page, x, y, tiles[idx].name, tiles[idx].id);
        }
    }

    for (int i = 0; i < 4; i++) {
        if (s_dots[i]) {
            if (i < s_pageCount) {
                lv_obj_clear_flag(s_dots[i], LV_OBJ_FLAG_HIDDEN);
                lv_obj_set_style_bg_color(s_dots[i], (i == 0) ? UI_COL_WHITE : UI_COL_TRACK, LV_PART_MAIN);
            } else {
                lv_obj_add_flag(s_dots[i], LV_OBJ_FLAG_HIDDEN);
            }
        }
    }
    lv_obj_scroll_to_x(s_gridPager, 0, LV_ANIM_OFF);
}

void ui_mainScreen_screen_init(void) {
    ui_mainScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_mainScreen);

    // Topbar matching Image 1
    ui_create_home_topbar(ui_mainScreen, &s_facLbl, &s_timeLbl, &s_wifiLbl, &s_tempLbl);

    // Paged 3x2 App Launcher
    s_gridPager = lv_obj_create(ui_mainScreen);
    lv_obj_remove_style_all(s_gridPager);
    lv_obj_set_size(s_gridPager, 320, 190);
    lv_obj_set_pos(s_gridPager, 0, 28);
    lv_obj_set_scroll_dir(s_gridPager, LV_DIR_HOR);
    lv_obj_set_scroll_snap_x(s_gridPager, LV_SCROLL_SNAP_CENTER);
    lv_obj_set_scrollbar_mode(s_gridPager, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(s_gridPager, on_pager_scroll, LV_EVENT_SCROLL_END, NULL);

    // Page indicator dots at bottom
    for (int i = 0; i < 4; i++) {
        s_dots[i] = lv_obj_create(ui_mainScreen);
        lv_obj_set_size(s_dots[i], 7, 7);
        lv_obj_set_pos(s_dots[i], 140 + i * 12, 224);
        lv_obj_clear_flag(s_dots[i], LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(s_dots[i], LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_border_width(s_dots[i], 0, LV_PART_MAIN);
        lv_obj_set_style_bg_color(s_dots[i], UI_COL_TRACK, LV_PART_MAIN);
    }

    ui_mainScreen_rebuild_icons();
    ui_mainScreen_refresh();
}

void ui_mainScreen_refresh(void) {
    if (!ui_mainScreen) return;

    if (s_facLbl) lv_label_set_text(s_facLbl, g_settings.facilityName);
    if (s_wifiLbl) {
        lv_obj_set_style_text_color(s_wifiLbl,
            g_runtime.wifiConnected ? UI_COL_GREEN_BRIGHT : UI_COL_MUTED, LV_PART_MAIN);
    }
    if (s_timeLbl) {
        char dt[32];
        hw_get_formatted_datetime(dt, sizeof(dt));
        lv_label_set_text(s_timeLbl, dt);
    }
    if (s_tempLbl) {
        bool poolOnly = (g_settings.systemMode == SYS_MODE_POOL_ONLY);
        float c = poolOnly ? g_runtime.poolCurrentTempC : g_runtime.jacuzziCurrentTempC;
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f%s", app_display_temp(c), app_temp_unit_str());
        lv_label_set_text(s_tempLbl, buf);
    }
}

void ui_mainScreen_screen_destroy(void) {
    if (ui_mainScreen) lv_obj_del(ui_mainScreen);
    ui_mainScreen = NULL;
}

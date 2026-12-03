#ifndef UI_THEME_H
#define UI_THEME_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

// Color Palette replicating the 4 reference images
#define UI_COL_BG_DARK     lv_color_hex(0x070B14)
#define UI_COL_TOPBAR_BG   lv_color_hex(0x0B1322)
#define UI_COL_CARD_BG     lv_color_hex(0x101B2E)
#define UI_COL_CARD_ALT    lv_color_hex(0x182740)
#define UI_COL_TRACK       lv_color_hex(0x1E2F4A)
#define UI_COL_CYAN        lv_color_hex(0x00D4FF)
#define UI_COL_CYAN_DARK   lv_color_hex(0x005670)
#define UI_COL_AMBER       lv_color_hex(0xF5A623)
#define UI_COL_ORANGE      lv_color_hex(0xFF6B2B)
#define UI_COL_GREEN       lv_color_hex(0x1E9E5A)
#define UI_COL_GREEN_BRIGHT lv_color_hex(0x2ECC71)
#define UI_COL_RED         lv_color_hex(0xE74C3C)
#define UI_COL_RED_DARK    lv_color_hex(0x3B1214)
#define UI_COL_WHITE       lv_color_hex(0xFFFFFF)
#define UI_COL_MUTED       lv_color_hex(0x8EA2BC)

void ui_style_screen_bg(lv_obj_t *scr);
void ui_make_touch_friendly(lv_obj_t *obj);

// Topbars matching Images 1-4
lv_obj_t *ui_create_home_topbar(lv_obj_t *parent, lv_obj_t **out_fac_lbl,
                                lv_obj_t **out_time_lbl, lv_obj_t **out_wifi_lbl,
                                lv_obj_t **out_temp_lbl);

lv_obj_t *ui_create_sub_topbar(lv_obj_t *parent, const char *left_text,
                               bool back_on_left, lv_event_cb_t back_cb,
                               lv_obj_t **out_left_lbl, lv_obj_t **out_time_temp_lbl,
                               lv_obj_t **out_wifi_lbl);

lv_obj_t *ui_create_scroll_body(lv_obj_t *parent, lv_coord_t top_y);
lv_obj_t *ui_create_card(lv_obj_t *parent, lv_color_t border_col, lv_coord_t height);

// Small vector icons
void ui_draw_heat_icon(lv_obj_t *parent, lv_coord_t x, lv_coord_t y);
void ui_draw_airflow_icon(lv_obj_t *parent, lv_color_t col);
void ui_draw_bulb_graphic(lv_obj_t *parent, lv_color_t col);

// Large 3x2 Tile Icons (Image 1 & Image 4)
void ui_draw_tile_jacuzzi(lv_obj_t *parent);
void ui_draw_tile_pool(lv_obj_t *parent);
void ui_draw_tile_lighting(lv_obj_t *parent);
void ui_draw_tile_heater(lv_obj_t *parent);
void ui_draw_tile_pumps(lv_obj_t *parent);
void ui_draw_tile_sanitize(lv_obj_t *parent);
void ui_draw_tile_settings(lv_obj_t *parent);

void ui_draw_tile_connections(lv_obj_t *parent);
void ui_draw_tile_io_relays(lv_obj_t *parent);
void ui_draw_tile_system(lv_obj_t *parent);
void ui_draw_tile_display(lv_obj_t *parent);
void ui_draw_tile_schedules(lv_obj_t *parent);
void ui_draw_tile_advanced(lv_obj_t *parent);

#ifdef __cplusplus
}
#endif

#endif // UI_THEME_H

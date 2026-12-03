#ifndef UI_THEME_H
#define UI_THEME_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

// Color Palette replicating the reference UI
#define UI_COL_BG_DARK     lv_color_hex(0x070B14)
#define UI_COL_TOPBAR_BG   lv_color_hex(0x0B1220)
#define UI_COL_CARD_BG     lv_color_hex(0x0E1728)
#define UI_COL_CARD_ALT    lv_color_hex(0x132036)
#define UI_COL_TRACK       lv_color_hex(0x1B2B42)
#define UI_COL_CYAN        lv_color_hex(0x00D4FF)
#define UI_COL_CYAN_DARK   lv_color_hex(0x005670)
#define UI_COL_AMBER       lv_color_hex(0xF5A623)
#define UI_COL_GREEN       lv_color_hex(0x2ECC71)
#define UI_COL_RED         lv_color_hex(0xE74C3C)
#define UI_COL_RED_DARK    lv_color_hex(0x3B1214)
#define UI_COL_WHITE       lv_color_hex(0xFFFFFF)
#define UI_COL_MUTED       lv_color_hex(0x8EA2BC)

// Shared layout helpers
void ui_style_screen_bg(lv_obj_t *scr);
void ui_make_touch_friendly(lv_obj_t *obj);

lv_obj_t *ui_create_topbar(lv_obj_t *parent, const char *title, bool show_back,
                           lv_event_cb_t back_cb, lv_obj_t **out_title_lbl,
                           lv_obj_t **out_wifi_lbl, lv_obj_t **out_time_lbl);

lv_obj_t *ui_create_scroll_body(lv_obj_t *parent);
lv_obj_t *ui_create_card(lv_obj_t *parent, lv_color_t border_col, lv_coord_t height);

// Code-drawn vector-style graphics (zero image flash/RAM overhead)
void ui_draw_heat_icon(lv_obj_t *parent, lv_coord_t x, lv_coord_t y);
void ui_draw_jacuzzi_graphic(lv_obj_t *parent, lv_color_t col);
void ui_draw_pool_graphic(lv_obj_t *parent, lv_color_t col);
void ui_draw_bulb_graphic(lv_obj_t *parent, lv_color_t col);
void ui_draw_sanitize_graphic(lv_obj_t *parent, lv_color_t col);

#ifdef __cplusplus
}
#endif

#endif // UI_THEME_H

#include "ui_theme.h"
#include "app_state.h"

void ui_style_screen_bg(lv_obj_t *scr) {
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, UI_COL_BG_DARK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(scr, 0, LV_PART_MAIN);
}

void ui_make_touch_friendly(lv_obj_t *obj) {
    lv_obj_set_ext_click_area(obj, 8);
}

lv_obj_t *ui_create_home_topbar(lv_obj_t *parent, lv_obj_t **out_fac_lbl,
                                lv_obj_t **out_time_lbl, lv_obj_t **out_wifi_lbl,
                                lv_obj_t **out_temp_lbl) {
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_set_size(bar, 320, 26);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(bar, UI_COL_TOPBAR_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(bar, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(bar, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(bar, 0, LV_PART_MAIN);

    lv_obj_t *fac = lv_label_create(bar);
    lv_label_set_text(fac, g_settings.facilityName);
    lv_obj_set_style_text_font(fac, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(fac, UI_COL_CYAN, LV_PART_MAIN);
    lv_label_set_long_mode(fac, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(fac, 112);
    lv_obj_align(fac, LV_ALIGN_LEFT_MID, 8, 0);
    if (out_fac_lbl) *out_fac_lbl = fac;

    lv_obj_t *tm = lv_label_create(bar);
    lv_label_set_text(tm, "18:30");
    lv_obj_set_style_text_font(tm, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(tm, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(tm, LV_ALIGN_CENTER, 4, 0);
    if (out_time_lbl) *out_time_lbl = tm;

    lv_obj_t *tmp = lv_label_create(bar);
    lv_label_set_text(tmp, "38.5\xC2\xB0" "C");
    lv_obj_set_style_text_font(tmp, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(tmp, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(tmp, LV_ALIGN_RIGHT_MID, -8, 0);
    if (out_temp_lbl) *out_temp_lbl = tmp;

    lv_obj_t *wf = lv_label_create(bar);
    lv_label_set_text(wf, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(wf, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(wf, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(wf, LV_ALIGN_RIGHT_MID, -56, 0);
    if (out_wifi_lbl) *out_wifi_lbl = wf;

    return bar;
}

lv_obj_t *ui_create_sub_topbar(lv_obj_t *parent, const char *left_text,
                               bool back_on_left, lv_event_cb_t back_cb,
                               lv_obj_t **out_left_lbl, lv_obj_t **out_time_temp_lbl,
                               lv_obj_t **out_wifi_lbl) {
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_set_size(bar, 320, 28);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(bar, UI_COL_TOPBAR_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(bar, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(bar, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(bar, 0, LV_PART_MAIN);

    lv_obj_t *btn = lv_btn_create(bar);
    lv_obj_set_size(btn, 58, 22);
    lv_obj_set_style_bg_color(btn, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(btn, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(btn, 6, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(btn, 0, LV_PART_MAIN);
    ui_make_touch_friendly(btn);
    if (back_cb) lv_obj_add_event_cb(btn, back_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *blbl = lv_label_create(btn);
    lv_label_set_text(blbl, LV_SYMBOL_LEFT " Back");
    lv_obj_set_style_text_font(blbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(blbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_center(blbl);

    lv_obj_t *lbl = lv_label_create(bar);
    lv_label_set_text(lbl, left_text ? left_text : "");
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, UI_COL_CYAN, LV_PART_MAIN);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_CLIP);
    if (out_left_lbl) *out_left_lbl = lbl;

    if (back_on_left) {
        // Style like Image 4: [< Back] [TITLE] ... [18:30 | 38.5C]
        lv_obj_align(btn, LV_ALIGN_LEFT_MID, 6, 0);
        lv_obj_set_width(lbl, 118);
        lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 70, 0);
    } else {
        // Style like Images 2 & 3: [VILLA JACUZZI] [< Back] [18:30 | 38.5C]
        lv_obj_set_width(lbl, 112);
        lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 8, 0);
        lv_obj_align(btn, LV_ALIGN_CENTER, -14, 0);
    }

    lv_obj_t *wf = lv_label_create(bar);
    lv_label_set_text(wf, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(wf, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(wf, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(wf, LV_ALIGN_RIGHT_MID, -104, 0);
    if (out_wifi_lbl) *out_wifi_lbl = wf;

    lv_obj_t *tt = lv_label_create(bar);
    lv_label_set_text(tt, "18:30 | 38.5\xC2\xB0" "C");
    lv_obj_set_style_text_font(tt, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(tt, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(tt, LV_ALIGN_RIGHT_MID, -6, 0);
    if (out_time_temp_lbl) *out_time_temp_lbl = tt;

    return bar;
}

lv_obj_t *ui_create_scroll_body(lv_obj_t *parent, lv_coord_t top_y) {
    lv_obj_t *body = lv_obj_create(parent);
    lv_obj_set_size(body, 320, 240 - top_y);
    lv_obj_set_pos(body, 0, top_y);
    lv_obj_set_style_bg_opa(body, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(body, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(body, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_row(body, 8, LV_PART_MAIN);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(body, LV_DIR_VER);
    return body;
}

lv_obj_t *ui_create_card(lv_obj_t *parent, lv_color_t border_col, lv_coord_t height) {
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, height);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(card, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(card, border_col, LV_PART_MAIN);
    lv_obj_set_style_border_width(card, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(card, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_all(card, 8, LV_PART_MAIN);
    return card;
}

static lv_obj_t *make_icon_canvas(lv_obj_t *parent, lv_coord_t w, lv_coord_t h) {
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, w, h);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return c;
}

void ui_draw_heat_icon(lv_obj_t *parent, lv_coord_t x, lv_coord_t y) {
    static const lv_point_t l1[] = {{0, 12}, {3, 8}, {0, 4}, {3, 0}};
    static const lv_point_t l2[] = {{8, 12}, {11, 8}, {8, 4}, {11, 0}};
    static const lv_point_t l3[] = {{16, 12}, {19, 8}, {16, 4}, {19, 0}};
    static const lv_point_t base[] = {{0, 15}, {20, 15}};

    lv_obj_t *cont = make_icon_canvas(parent, 24, 18);
    lv_obj_set_pos(cont, x, y);

    const lv_point_t *pts[3] = {l1, l2, l3};
    for (int i = 0; i < 3; i++) {
        lv_obj_t *ln = lv_line_create(cont);
        lv_line_set_points(ln, pts[i], 4);
        lv_obj_set_style_line_width(ln, 2, LV_PART_MAIN);
        lv_obj_set_style_line_color(ln, UI_COL_AMBER, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(ln, true, LV_PART_MAIN);
    }
    lv_obj_t *bl = lv_line_create(cont);
    lv_line_set_points(bl, base, 2);
    lv_obj_set_style_line_width(bl, 2, LV_PART_MAIN);
    lv_obj_set_style_line_color(bl, UI_COL_AMBER, LV_PART_MAIN);
}

void ui_draw_airflow_icon(lv_obj_t *parent, lv_color_t col) {
    static const lv_point_t f1[] = {{0, 3}, {12, 3}, {14, 1}};
    static const lv_point_t f2[] = {{0, 7}, {15, 7}};
    static const lv_point_t f3[] = {{0, 11}, {12, 11}, {14, 13}};

    lv_obj_t *c = make_icon_canvas(parent, 18, 15);
    lv_obj_t *l1 = lv_line_create(c); lv_line_set_points(l1, f1, 3);
    lv_obj_t *l2 = lv_line_create(c); lv_line_set_points(l2, f2, 2);
    lv_obj_t *l3 = lv_line_create(c); lv_line_set_points(l3, f3, 3);
    lv_obj_t *ls[3] = {l1, l2, l3};
    for (int i = 0; i < 3; i++) {
        lv_obj_set_style_line_width(ls[i], 2, LV_PART_MAIN);
        lv_obj_set_style_line_color(ls[i], col, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(ls[i], true, LV_PART_MAIN);
    }
}

void ui_draw_bulb_graphic(lv_obj_t *parent, lv_color_t col) {
    lv_obj_t *c = make_icon_canvas(parent, 22, 22);
    lv_obj_t *globe = lv_obj_create(c);
    lv_obj_set_size(globe, 12, 12);
    lv_obj_set_pos(globe, 5, 2);
    lv_obj_clear_flag(globe, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(globe, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(globe, col, LV_PART_MAIN);
    lv_obj_set_style_border_width(globe, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(globe, LV_RADIUS_CIRCLE, LV_PART_MAIN);

    lv_obj_t *base = lv_obj_create(c);
    lv_obj_set_size(base, 6, 4);
    lv_obj_set_pos(base, 8, 15);
    lv_obj_clear_flag(base, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(base, col, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(base, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(base, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(base, 2, LV_PART_MAIN);
}

// -------- Large 3x2 Tile Icons (Image 1) --------
void ui_draw_tile_jacuzzi(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 38);
    lv_obj_t *tub = lv_obj_create(c);
    lv_obj_set_size(tub, 36, 16);
    lv_obj_set_pos(tub, 4, 18);
    lv_obj_clear_flag(tub, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(tub, lv_color_hex(0x0B3B54), LV_PART_MAIN);
    lv_obj_set_style_border_color(tub, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_border_width(tub, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(tub, 7, LV_PART_MAIN);

    const lv_coord_t bx[4] = {10, 18, 26, 20};
    const lv_coord_t by[4] = {9,  3,  9,  12};
    const lv_coord_t bs[4] = {6,  7,  5,  4};
    for (int i = 0; i < 4; i++) {
        lv_obj_t *b = lv_obj_create(c);
        lv_obj_set_size(b, bs[i], bs[i]);
        lv_obj_set_pos(b, bx[i], by[i]);
        lv_obj_clear_flag(b, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(b, UI_COL_CYAN, LV_PART_MAIN);
        lv_obj_set_style_border_width(b, 0, LV_PART_MAIN);
        lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    }
}

void ui_draw_tile_pool(lv_obj_t *parent) {
    static const lv_point_t r1[] = {{14, 22}, {14, 6}, {18, 3}};
    static const lv_point_t r2[] = {{28, 22}, {28, 6}, {32, 3}};
    static const lv_point_t s1[] = {{14, 11}, {28, 11}};
    static const lv_point_t s2[] = {{14, 17}, {28, 17}};
    static const lv_point_t w1[] = {{4, 26}, {11, 22}, {18, 26}, {25, 22}, {32, 26}, {39, 22}};
    static const lv_point_t w2[] = {{4, 33}, {11, 29}, {18, 33}, {25, 29}, {32, 33}, {39, 29}};

    lv_obj_t *c = make_icon_canvas(parent, 44, 38);
    const lv_point_t *lad[4] = {r1, r2, s1, s2};
    const uint16_t cnt[4] = {3, 3, 2, 2};
    for (int i = 0; i < 4; i++) {
        lv_obj_t *ln = lv_line_create(c);
        lv_line_set_points(ln, lad[i], cnt[i]);
        lv_obj_set_style_line_width(ln, 2, LV_PART_MAIN);
        lv_obj_set_style_line_color(ln, UI_COL_ORANGE, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(ln, true, LV_PART_MAIN);
    }
    lv_obj_t *lw1 = lv_line_create(c); lv_line_set_points(lw1, w1, 6);
    lv_obj_t *lw2 = lv_line_create(c); lv_line_set_points(lw2, w2, 6);
    lv_obj_set_style_line_width(lw1, 2, LV_PART_MAIN);
    lv_obj_set_style_line_color(lw1, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_line_width(lw2, 2, LV_PART_MAIN);
    lv_obj_set_style_line_color(lw2, UI_COL_CYAN, LV_PART_MAIN);
}

void ui_draw_tile_lighting(lv_obj_t *parent) {
    static const lv_point_t ray1[] = {{22, 1}, {22, 5}};
    static const lv_point_t ray2[] = {{7, 8}, {11, 11}};
    static const lv_point_t ray3[] = {{37, 8}, {33, 11}};
    static const lv_point_t ray4[] = {{6, 19}, {10, 19}};
    static const lv_point_t ray5[] = {{34, 19}, {38, 19}};

    lv_obj_t *c = make_icon_canvas(parent, 44, 38);
    lv_obj_t *bulb = lv_obj_create(c);
    lv_obj_set_size(bulb, 18, 18);
    lv_obj_set_pos(bulb, 13, 8);
    lv_obj_clear_flag(bulb, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(bulb, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(bulb, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(bulb, LV_RADIUS_CIRCLE, LV_PART_MAIN);

    lv_obj_t *base = lv_obj_create(c);
    lv_obj_set_size(base, 10, 7);
    lv_obj_set_pos(base, 17, 27);
    lv_obj_clear_flag(base, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(base, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_set_style_border_width(base, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(base, 2, LV_PART_MAIN);

    const lv_point_t *rays[5] = {ray1, ray2, ray3, ray4, ray5};
    for (int i = 0; i < 5; i++) {
        lv_obj_t *ln = lv_line_create(c);
        lv_line_set_points(ln, rays[i], 2);
        lv_obj_set_style_line_width(ln, 2, LV_PART_MAIN);
        lv_obj_set_style_line_color(ln, UI_COL_AMBER, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(ln, true, LV_PART_MAIN);
    }
}

void ui_draw_tile_heater(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 38);
    lv_obj_t *outer = lv_obj_create(c);
    lv_obj_set_size(outer, 24, 28);
    lv_obj_set_pos(outer, 10, 6);
    lv_obj_clear_flag(outer, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(outer, UI_COL_ORANGE, LV_PART_MAIN);
    lv_obj_set_style_border_width(outer, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(outer, 12, LV_PART_MAIN);

    lv_obj_t *inner = lv_obj_create(c);
    lv_obj_set_size(inner, 12, 16);
    lv_obj_set_pos(inner, 16, 15);
    lv_obj_clear_flag(inner, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(inner, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(inner, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(inner, 6, LV_PART_MAIN);
}

void ui_draw_tile_pumps(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 38);
    lv_obj_t *arc = lv_arc_create(c);
    lv_obj_set_size(arc, 34, 34);
    lv_obj_center(arc);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_angles(arc, 20, 210);
    lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(arc, 3, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 3, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, UI_COL_CYAN, LV_PART_INDICATOR);

    lv_obj_t *hub = lv_label_create(c);
    lv_label_set_text(hub, LV_SYMBOL_REFRESH);
    lv_obj_set_style_text_font(hub, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(hub, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_center(hub);
}

void ui_draw_tile_sanitize(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 38);
    lv_obj_t *ring = lv_obj_create(c);
    lv_obj_set_size(ring, 28, 28);
    lv_obj_center(ring);
    lv_obj_clear_flag(ring, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ring, lv_color_hex(0x0D3B26), LV_PART_MAIN);
    lv_obj_set_style_border_color(ring, UI_COL_GREEN_BRIGHT, LV_PART_MAIN);
    lv_obj_set_style_border_width(ring, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(ring, 8, LV_PART_MAIN);

    lv_obj_t *plus = lv_label_create(ring);
    lv_label_set_text(plus, LV_SYMBOL_PLUS);
    lv_obj_set_style_text_font(plus, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(plus, UI_COL_GREEN_BRIGHT, LV_PART_MAIN);
    lv_obj_center(plus);
}

void ui_draw_tile_settings(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 38);
    lv_obj_t *lbl = lv_label_create(c);
    lv_label_set_text(lbl, LV_SYMBOL_SETTINGS);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_28, LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_center(lbl);
}

// -------- Large 3x2 Settings Hub Icons (Image 4) --------
void ui_draw_tile_connections(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 34);
    lv_obj_t *wf = lv_label_create(c);
    lv_label_set_text(wf, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(wf, &lv_font_montserrat_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(wf, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(wf, LV_ALIGN_LEFT_MID, 4, 0);

    lv_obj_t *bt = lv_label_create(c);
    lv_label_set_text(bt, LV_SYMBOL_BLUETOOTH);
    lv_obj_set_style_text_font(bt, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(bt, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(bt, LV_ALIGN_RIGHT_MID, -4, 4);
}

void ui_draw_tile_io_relays(lv_obj_t *parent) {
    static const lv_point_t p1[] = {{10, 6}, {10, 28}};
    static const lv_point_t p2[] = {{22, 4}, {22, 30}};
    static const lv_point_t p3[] = {{34, 6}, {34, 28}};
    lv_obj_t *c = make_icon_canvas(parent, 44, 34);
    const lv_point_t *pts[3] = {p1, p2, p3};
    for (int i = 0; i < 3; i++) {
        lv_obj_t *ln = lv_line_create(c);
        lv_line_set_points(ln, pts[i], 2);
        lv_obj_set_style_line_width(ln, 2, LV_PART_MAIN);
        lv_obj_set_style_line_color(ln, UI_COL_ORANGE, LV_PART_MAIN);
        lv_obj_t *node = lv_obj_create(c);
        lv_obj_set_size(node, 8, 8);
        lv_obj_set_pos(node, 6 + i * 12, (i == 1) ? 13 : 8);
        lv_obj_clear_flag(node, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(node, UI_COL_AMBER, LV_PART_MAIN);
        lv_obj_set_style_border_width(node, 0, LV_PART_MAIN);
        lv_obj_set_style_radius(node, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    }
}

void ui_draw_tile_system(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 34);
    lv_obj_t *chip = lv_obj_create(c);
    lv_obj_set_size(chip, 28, 28);
    lv_obj_center(chip);
    lv_obj_clear_flag(chip, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(chip, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(chip, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_set_style_border_width(chip, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(chip, 4, LV_PART_MAIN);

    lv_obj_t *g = lv_label_create(chip);
    lv_label_set_text(g, LV_SYMBOL_SETTINGS);
    lv_obj_set_style_text_font(g, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(g, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_center(g);
}

void ui_draw_tile_display(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 34);
    lv_obj_t *mon = lv_obj_create(c);
    lv_obj_set_size(mon, 34, 22);
    lv_obj_align(mon, LV_ALIGN_TOP_MID, 0, 2);
    lv_obj_clear_flag(mon, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(mon, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(mon, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(mon, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(mon, 3, LV_PART_MAIN);

    lv_obj_t *sun = lv_label_create(mon);
    lv_label_set_text(sun, LV_SYMBOL_EYE_OPEN);
    lv_obj_set_style_text_font(sun, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(sun, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_center(sun);

    lv_obj_t *stand = lv_obj_create(c);
    lv_obj_set_size(stand, 14, 4);
    lv_obj_align(stand, LV_ALIGN_BOTTOM_MID, 0, -2);
    lv_obj_clear_flag(stand, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(stand, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_border_width(stand, 0, LV_PART_MAIN);
}

void ui_draw_tile_schedules(lv_obj_t *parent) {
    lv_obj_t *c = make_icon_canvas(parent, 44, 34);
    lv_obj_t *clk = lv_obj_create(c);
    lv_obj_set_size(clk, 28, 28);
    lv_obj_center(clk);
    lv_obj_clear_flag(clk, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(clk, UI_COL_CARD_ALT, LV_PART_MAIN);
    lv_obj_set_style_border_color(clk, UI_COL_ORANGE, LV_PART_MAIN);
    lv_obj_set_style_border_width(clk, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(clk, LV_RADIUS_CIRCLE, LV_PART_MAIN);

    static const lv_point_t hands[] = {{12, 6}, {12, 12}, {17, 14}};
    lv_obj_t *hl = lv_line_create(clk);
    lv_line_set_points(hl, hands, 3);
    lv_obj_set_style_line_width(hl, 2, LV_PART_MAIN);
    lv_obj_set_style_line_color(hl, UI_COL_AMBER, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(hl, true, LV_PART_MAIN);
}

void ui_draw_tile_advanced(lv_obj_t *parent) {
    static const lv_point_t s1[] = {{6, 8},  {38, 8}};
    static const lv_point_t s2[] = {{6, 17}, {38, 17}};
    static const lv_point_t s3[] = {{6, 26}, {38, 26}};
    lv_obj_t *c = make_icon_canvas(parent, 44, 34);
    const lv_point_t *pts[3] = {s1, s2, s3};
    const lv_coord_t kx[3] = {14, 28, 18};
    for (int i = 0; i < 3; i++) {
        lv_obj_t *ln = lv_line_create(c);
        lv_line_set_points(ln, pts[i], 2);
        lv_obj_set_style_line_width(ln, 2, LV_PART_MAIN);
        lv_obj_set_style_line_color(ln, UI_COL_RED, LV_PART_MAIN);

        lv_obj_t *knob = lv_obj_create(c);
        lv_obj_set_size(knob, 8, 8);
        lv_obj_set_pos(knob, kx[i], 4 + i * 9);
        lv_obj_clear_flag(knob, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(knob, UI_COL_WHITE, LV_PART_MAIN);
        lv_obj_set_style_border_width(knob, 0, LV_PART_MAIN);
        lv_obj_set_style_radius(knob, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    }
}

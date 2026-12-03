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

lv_obj_t *ui_create_topbar(lv_obj_t *parent, const char *title, bool show_back,
                           lv_event_cb_t back_cb, lv_obj_t **out_title_lbl,
                           lv_obj_t **out_wifi_lbl, lv_obj_t **out_time_lbl) {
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

    if (show_back && back_cb) {
        lv_obj_t *btn = lv_btn_create(bar);
        lv_obj_set_size(btn, 64, 24);
        lv_obj_align(btn, LV_ALIGN_LEFT_MID, 4, 0);
        lv_obj_set_style_bg_color(btn, UI_COL_CARD_ALT, LV_PART_MAIN);
        lv_obj_set_style_border_color(btn, UI_COL_CYAN, LV_PART_MAIN);
        lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
        lv_obj_set_style_radius(btn, 6, LV_PART_MAIN);
        lv_obj_set_style_shadow_width(btn, 0, LV_PART_MAIN);
        ui_make_touch_friendly(btn);
        lv_obj_add_event_cb(btn, back_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_t *blbl = lv_label_create(btn);
        lv_label_set_text(blbl, LV_SYMBOL_LEFT " Home");
        lv_obj_set_style_text_font(blbl, &lv_font_montserrat_12, LV_PART_MAIN);
        lv_obj_set_style_text_color(blbl, UI_COL_CYAN, LV_PART_MAIN);
        lv_obj_center(blbl);
    }

    lv_obj_t *tlbl = lv_label_create(bar);
    lv_label_set_text(tlbl, title ? title : "");
    lv_obj_set_style_text_font(tlbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_style_text_color(tlbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_label_set_long_mode(tlbl, LV_LABEL_LONG_CLIP);
    if (show_back) {
        lv_obj_set_width(tlbl, 118);
        lv_obj_align(tlbl, LV_ALIGN_LEFT_MID, 74, 0);
    } else {
        lv_obj_set_width(tlbl, 170);
        lv_obj_align(tlbl, LV_ALIGN_LEFT_MID, 8, 0);
    }
    if (out_title_lbl) *out_title_lbl = tlbl;

    // Right: Date/Time + Wi-Fi indicator
    lv_obj_t *time_lbl = lv_label_create(bar);
    lv_label_set_text(time_lbl, "03 Dec 18:30");
    lv_obj_set_style_text_font(time_lbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(time_lbl, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(time_lbl, LV_ALIGN_RIGHT_MID, -24, 0);
    if (out_time_lbl) *out_time_lbl = time_lbl;

    lv_obj_t *wifi_lbl = lv_label_create(bar);
    lv_label_set_text(wifi_lbl, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(wifi_lbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(wifi_lbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(wifi_lbl, LV_ALIGN_RIGHT_MID, -6, 0);
    if (out_wifi_lbl) *out_wifi_lbl = wifi_lbl;

    return bar;
}

lv_obj_t *ui_create_scroll_body(lv_obj_t *parent) {
    lv_obj_t *body = lv_obj_create(parent);
    lv_obj_set_size(body, 320, 212);
    lv_obj_set_pos(body, 0, 28);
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

// 3 wavy vertical heat lines drawn with lv_line
void ui_draw_heat_icon(lv_obj_t *parent, lv_coord_t x, lv_coord_t y) {
    static const lv_point_t l1[] = {{0, 12}, {3, 8}, {0, 4}, {3, 0}};
    static const lv_point_t l2[] = {{8, 12}, {11, 8}, {8, 4}, {11, 0}};
    static const lv_point_t l3[] = {{16, 12}, {19, 8}, {16, 4}, {19, 0}};

    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_remove_style_all(cont);
    lv_obj_set_size(cont, 24, 16);
    lv_obj_set_pos(cont, x, y);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    const lv_point_t *pts[3] = {l1, l2, l3};
    for (int i = 0; i < 3; i++) {
        lv_obj_t *ln = lv_line_create(cont);
        lv_line_set_points(ln, pts[i], 4);
        lv_obj_set_style_line_width(ln, 2, LV_PART_MAIN);
        lv_obj_set_style_line_color(ln, UI_COL_AMBER, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(ln, true, LV_PART_MAIN);
    }
}

// Minimalist Jacuzzi bubble/spa emblem drawn with shapes
void ui_draw_jacuzzi_graphic(lv_obj_t *parent, lv_color_t col) {
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, 26, 22);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    // Tub basin (rounded bottom box)
    lv_obj_t *tub = lv_obj_create(c);
    lv_obj_set_size(tub, 22, 10);
    lv_obj_set_pos(tub, 2, 11);
    lv_obj_clear_flag(tub, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(tub, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(tub, col, LV_PART_MAIN);
    lv_obj_set_style_border_width(tub, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(tub, 4, LV_PART_MAIN);

    // 3 rising bubbles
    const lv_coord_t bx[3] = {5, 11, 17};
    const lv_coord_t by[3] = {4, 1, 5};
    const lv_coord_t bs[3] = {4, 5, 4};
    for (int i = 0; i < 3; i++) {
        lv_obj_t *b = lv_obj_create(c);
        lv_obj_set_size(b, bs[i], bs[i]);
        lv_obj_set_pos(b, bx[i], by[i]);
        lv_obj_clear_flag(b, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(b, col, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_width(b, 0, LV_PART_MAIN);
        lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    }
}

// Minimalist Pool wave emblem drawn with lv_line
void ui_draw_pool_graphic(lv_obj_t *parent, lv_color_t col) {
    static const lv_point_t w1[] = {{1, 5}, {6, 1}, {12, 5}, {18, 1}, {23, 5}};
    static const lv_point_t w2[] = {{1, 12}, {6, 8}, {12, 12}, {18, 8}, {23, 12}};

    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, 26, 18);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *ln1 = lv_line_create(c);
    lv_line_set_points(ln1, w1, 5);
    lv_obj_set_style_line_width(ln1, 2, LV_PART_MAIN);
    lv_obj_set_style_line_color(ln1, col, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(ln1, true, LV_PART_MAIN);

    lv_obj_t *ln2 = lv_line_create(c);
    lv_line_set_points(ln2, w2, 5);
    lv_obj_set_style_line_width(ln2, 2, LV_PART_MAIN);
    lv_obj_set_style_line_color(ln2, col, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(ln2, true, LV_PART_MAIN);
}

// Minimalist glowing bulb emblem drawn with shapes
void ui_draw_bulb_graphic(lv_obj_t *parent, lv_color_t col) {
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, 22, 22);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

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

// Minimalist droplet/sanitizer shield drawn with shapes
void ui_draw_sanitize_graphic(lv_obj_t *parent, lv_color_t col) {
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, 22, 22);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *ring = lv_obj_create(c);
    lv_obj_set_size(ring, 16, 16);
    lv_obj_set_pos(ring, 3, 3);
    lv_obj_clear_flag(ring, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(ring, col, LV_PART_MAIN);
    lv_obj_set_style_border_width(ring, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(ring, 5, LV_PART_MAIN);

    lv_obj_t *plus = lv_label_create(ring);
    lv_label_set_text(plus, "+");
    lv_obj_set_style_text_font(plus, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(plus, col, LV_PART_MAIN);
    lv_obj_center(plus);
}

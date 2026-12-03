#include "ui.h"
#include "ui_theme.h"
#include "app_state.h"

lv_obj_t * ui_wellcomeScreen = NULL;
lv_obj_t * ui_wellcomeScreenLoadingBar = NULL;
lv_obj_t * ui_wellcomeScreenLoadinTextLabel = NULL;

static lv_obj_t * s_pctLabel = NULL;

void ui_wellcomeScreen_screen_init(void) {
    ui_wellcomeScreen = lv_obj_create(NULL);
    ui_style_screen_bg(ui_wellcomeScreen);

    // Top glowing cyan accent strip
    lv_obj_t *topStrip = lv_obj_create(ui_wellcomeScreen);
    lv_obj_set_size(topStrip, 320, 3);
    lv_obj_set_pos(topStrip, 0, 0);
    lv_obj_set_style_bg_color(topStrip, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(topStrip, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(topStrip, 0, LV_PART_MAIN);

    // Code-drawn company emblem ring
    lv_obj_t *ring = lv_arc_create(ui_wellcomeScreen);
    lv_obj_set_size(ring, 52, 52);
    lv_obj_align(ring, LV_ALIGN_TOP_MID, 0, 14);
    lv_arc_set_bg_angles(ring, 0, 360);
    lv_arc_set_angles(ring, 20, 310);
    lv_obj_remove_style(ring, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(ring, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(ring, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_width(ring, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(ring, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_arc_color(ring, UI_COL_CYAN, LV_PART_INDICATOR);

    lv_obj_t *alTxt = lv_label_create(ring);
    lv_label_set_text(alTxt, "AL");
    lv_obj_set_style_text_font(alTxt, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(alTxt, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_center(alTxt);

    // Company Brand Header
    lv_obj_t *compLbl = lv_label_create(ui_wellcomeScreen);
    lv_label_set_text(compLbl, "ALI LABS INDUSTRIES");
    lv_obj_set_style_text_font(compLbl, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(compLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(compLbl, LV_ALIGN_TOP_MID, -6, 72);

    lv_obj_t *tmLbl = lv_label_create(ui_wellcomeScreen);
    lv_label_set_text(tmLbl, "TM");
    lv_obj_set_style_text_font(tmLbl, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(tmLbl, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align_to(tmLbl, compLbl, LV_ALIGN_OUT_RIGHT_TOP, 3, -2);

    lv_obj_t *subLbl = lv_label_create(ui_wellcomeScreen);
    lv_label_set_text(subLbl, "LLC  |  Smart Spa & Pool Platform  |  Est. 2010");
    lv_obj_set_style_text_font(subLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(subLbl, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(subLbl, LV_ALIGN_TOP_MID, 0, 98);

    // Firmware / Build / Serial info card
    lv_obj_t *infoBox = lv_obj_create(ui_wellcomeScreen);
    lv_obj_set_size(infoBox, 288, 46);
    lv_obj_align(infoBox, LV_ALIGN_TOP_MID, 0, 122);
    lv_obj_clear_flag(infoBox, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(infoBox, UI_COL_CARD_BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(infoBox, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_border_width(infoBox, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(infoBox, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_all(infoBox, 6, LV_PART_MAIN);

    lv_obj_t *fwLbl = lv_label_create(infoBox);
    lv_label_set_text_fmt(fwLbl, "FW: v%s   Build: %s", FW_VERSION_STR, FW_BUILD_STR);
    lv_obj_set_style_text_font(fwLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(fwLbl, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(fwLbl, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *snLbl = lv_label_create(infoBox);
    lv_label_set_text_fmt(snLbl, "SN: %s   |   alilabs.net", g_runtime.serialNumber);
    lv_obj_set_style_text_font(snLbl, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(snLbl, UI_COL_MUTED, LV_PART_MAIN);
    lv_obj_align(snLbl, LV_ALIGN_BOTTOM_MID, 0, 0);

    // Booting status text + %
    ui_wellcomeScreenLoadinTextLabel = lv_label_create(ui_wellcomeScreen);
    lv_label_set_text(ui_wellcomeScreenLoadinTextLabel, "Loading NVS Configuration...");
    lv_obj_set_style_text_font(ui_wellcomeScreenLoadinTextLabel, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(ui_wellcomeScreenLoadinTextLabel, UI_COL_WHITE, LV_PART_MAIN);
    lv_obj_align(ui_wellcomeScreenLoadinTextLabel, LV_ALIGN_BOTTOM_LEFT, 18, -40);

    s_pctLabel = lv_label_create(ui_wellcomeScreen);
    lv_label_set_text(s_pctLabel, "0%");
    lv_obj_set_style_text_font(s_pctLabel, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_pctLabel, UI_COL_CYAN, LV_PART_MAIN);
    lv_obj_align(s_pctLabel, LV_ALIGN_BOTTOM_RIGHT, -18, -40);

    // Progress Bar
    ui_wellcomeScreenLoadingBar = lv_bar_create(ui_wellcomeScreen);
    lv_obj_set_size(ui_wellcomeScreenLoadingBar, 284, 16);
    lv_obj_align(ui_wellcomeScreenLoadingBar, LV_ALIGN_BOTTOM_MID, 0, -18);
    lv_bar_set_range(ui_wellcomeScreenLoadingBar, 0, 100);
    lv_bar_set_value(ui_wellcomeScreenLoadingBar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ui_wellcomeScreenLoadingBar, UI_COL_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(ui_wellcomeScreenLoadingBar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(ui_wellcomeScreenLoadingBar, 8, LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_wellcomeScreenLoadingBar, UI_COL_CYAN, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(ui_wellcomeScreenLoadingBar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(ui_wellcomeScreenLoadingBar, 8, LV_PART_INDICATOR);
}

void ui_wellcomeScreen_set_progress(int32_t pct, uint32_t elapsed_ms) {
    if (!ui_wellcomeScreenLoadingBar) return;
    lv_bar_set_value(ui_wellcomeScreenLoadingBar, pct, LV_ANIM_OFF);

    if (s_pctLabel) {
        lv_label_set_text_fmt(s_pctLabel, "%d%%", (int)pct);
    }

    if (ui_wellcomeScreenLoadinTextLabel) {
        if (elapsed_ms < 1000) {
            lv_label_set_text(ui_wellcomeScreenLoadinTextLabel, "Loading NVS Settings...");
        } else if (elapsed_ms < 2200) {
            lv_label_set_text(ui_wellcomeScreenLoadinTextLabel, "Initializing Display & Touch...");
        } else if (elapsed_ms < 3300) {
            lv_label_set_text(ui_wellcomeScreenLoadinTextLabel, "Starting Wi-Fi & Radio Services...");
        } else {
            lv_label_set_text(ui_wellcomeScreenLoadinTextLabel, "Launching Control Interface...");
        }
    }
}

void ui_wellcomeScreen_screen_destroy(void) {
    if (ui_wellcomeScreen) lv_obj_del(ui_wellcomeScreen);
    ui_wellcomeScreen = NULL;
    ui_wellcomeScreenLoadingBar = NULL;
    ui_wellcomeScreenLoadinTextLabel = NULL;
    s_pctLabel = NULL;
}

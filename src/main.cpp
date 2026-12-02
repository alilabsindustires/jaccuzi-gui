#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <lvgl.h>
#include "ui/ui.h"

// Display resolution (Landscape 320x240)
static const uint16_t SCREEN_WIDTH  = 320;
static const uint16_t SCREEN_HEIGHT = 240;

// XPT2046 Touch pins (shared SPI2_HOST / HSPI: MISO=12, MOSI=13, SCLK=14)
static const uint8_t TOUCH_CS_PIN  = 33;
static const uint8_t TOUCH_IRQ_PIN = 36;

// Splash screen duration (4 seconds)
static const uint32_t SPLASH_DURATION_MS = 4000;

TFT_eSPI tft = TFT_eSPI();
XPT2046_Touchscreen ts(TOUCH_CS_PIN, TOUCH_IRQ_PIN);

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[SCREEN_WIDTH * 20];

static bool splash_done = false;
static uint32_t splash_start_ms = 0;

// Display flush callback for LVGL
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t *)&color_p->full, w * h, true);
    tft.endWrite();

    lv_disp_flush_ready(disp);
}

// Touchpad read callback for LVGL
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
    if (ts.tirqTouched() && ts.touched()) {
        TS_Point p = ts.getPoint();

        // Map raw XPT2046 values to 320x240 landscape coordinates
        int16_t x = map(p.x, 200, 3800, 0, SCREEN_WIDTH);
        int16_t y = map(p.y, 240, 3800, 0, SCREEN_HEIGHT);

        x = constrain(x, 0, SCREEN_WIDTH - 1);
        y = constrain(y, 0, SCREEN_HEIGHT - 1);

        data->state = LV_INDEV_STATE_PR;
        data->point.x = x;
        data->point.y = y;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}

void setup() {
    Serial.begin(115200);

    // Ensure backlight is ON (IO27)
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);

    // Initialize display (1 = Landscape 320x240; use 3 if upside-down)
    tft.begin();
    tft.setRotation(1);

    // Initialize touch on the same SPI bus
    ts.begin(tft.getSPIinstance());
    ts.setRotation(1);

    // Initialize LVGL
    lv_init();
    lv_disp_draw_buf_init(&draw_buf, buf1, NULL, SCREEN_WIDTH * 20);

    // Register display driver
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = SCREEN_WIDTH;
    disp_drv.ver_res = SCREEN_HEIGHT;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    // Register touch input driver
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touchpad_read;
    lv_indev_drv_register(&indev_drv);

    // Initialize SquareLine Studio UI (loads ui_wellcomeScreen)
    ui_init();

    // Configure loading bar range 0..100
    if (ui_wellcomeScreenLoadingBar != NULL) {
        lv_bar_set_range(ui_wellcomeScreenLoadingBar, 0, 100);
        lv_bar_set_value(ui_wellcomeScreenLoadingBar, 0, LV_ANIM_OFF);
    }

    splash_start_ms = millis();
}

void loop() {
    if (!splash_done) {
        uint32_t elapsed = millis() - splash_start_ms;
        int32_t progress = map(min(elapsed, SPLASH_DURATION_MS), 0, SPLASH_DURATION_MS, 0, 100);

        if (ui_wellcomeScreenLoadingBar != NULL) {
            lv_bar_set_value(ui_wellcomeScreenLoadingBar, progress, LV_ANIM_OFF);
        }

        if (elapsed >= SPLASH_DURATION_MS) {
            splash_done = true;
            lv_scr_load_anim(ui_mainScreen, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, true);
        }
    }

    lv_timer_handler();
    delay(5);
}

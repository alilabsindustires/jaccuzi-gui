#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <lvgl.h>

#include "app_state.h"
#include "hw_manager.h"
#include "ui/ui.h"

static const uint16_t SCREEN_WIDTH       = 320;
static const uint16_t SCREEN_HEIGHT      = 240;
static const uint8_t  TOUCH_CS_PIN       = 33;
static const uint8_t  TOUCH_IRQ_PIN      = 36;
static const uint32_t SPLASH_DURATION_MS = 4000;

TFT_eSPI tft = TFT_eSPI();
XPT2046_Touchscreen ts(TOUCH_CS_PIN, TOUCH_IRQ_PIN);

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[SCREEN_WIDTH * 24];

static SemaphoreHandle_t g_lvglMutex = NULL;
static bool     s_splashDone    = false;
static uint32_t s_splashStartMs = 0;

void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t *)&color_p->full, w * h, true);
    tft.endWrite();

    lv_disp_flush_ready(disp);
}

void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
    if (ts.tirqTouched() && ts.touched()) {
        TS_Point p = ts.getPoint();
        hw_update_raw_touch_sample((uint16_t)p.x, (uint16_t)p.y, true);

        int32_t xMin = g_settings.touchXMin;
        int32_t xMax = g_settings.touchXMax;
        int32_t yMin = g_settings.touchYMin;
        int32_t yMax = g_settings.touchYMax;
        if (xMax == xMin) xMax = xMin + 100;
        if (yMax == yMin) yMax = yMin + 100;

        int16_t x = map(p.x, xMin, xMax, 0, SCREEN_WIDTH);
        int16_t y = map(p.y, yMin, yMax, 0, SCREEN_HEIGHT);

        data->state   = LV_INDEV_STATE_PR;
        data->point.x = constrain(x, 0, SCREEN_WIDTH - 1);
        data->point.y = constrain(y, 0, SCREEN_HEIGHT - 1);

        static uint32_t lastTouchLog = 0;
        if (millis() - lastTouchLog > 250) {
            lastTouchLog = millis();
            Serial.printf("[TOUCH] raw=(%d,%d) -> (%d,%d)\n", p.x, p.y, data->point.x, data->point.y);
        }
    } else {
        hw_update_raw_touch_sample(0, 0, false);
        data->state = LV_INDEV_STATE_REL;
    }
}

static void gui_task(void *pvParameters) {
    for (;;) {
        if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            if (!s_splashDone) {
                uint32_t elapsed = millis() - s_splashStartMs;
                int32_t progress = map(min(elapsed, SPLASH_DURATION_MS), 0, SPLASH_DURATION_MS, 0, 100);
                ui_update_boot_progress(progress, elapsed);

                if (elapsed >= SPLASH_DURATION_MS) {
                    s_splashDone = true;
                    ui_enter_main_screen();
                }
            }
            lv_timer_handler();
            xSemaphoreGive(g_lvglMutex);
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("[BOOT] Starting Ali Labs Spa/Pool GUI...");

    // 1. Load saved settings from NVS flash before UI initializes
    app_settings_load();
    Serial.println("[BOOT] NVS settings loaded.");

    // 2. Initialize backlight PWM, green LED PWM, LDR, MAC serial, Wi-Fi/NTP
    hw_init_early();
    Serial.printf("[BOOT] Hardware init OK. SN=%s\n", g_runtime.serialNumber);

    // 3. Initialize touch BEFORE tft.begin() because XPT2046::begin(spi) calls spi.begin() with no pins!
    // HW-950 landscape: tft.setRotation(1) + ts.setRotation(1) with X inverted (3800->200) and Y normal (240->3800)
    ts.begin(tft.getSPIinstance());
    ts.setRotation(1);
    tft.begin();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);
    Serial.println("[BOOT] Display & Touch initialized.");

    // 4. Initialize LVGL
    lv_init();
    lv_disp_draw_buf_init(&draw_buf, buf1, NULL, SCREEN_WIDTH * 24);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res  = SCREEN_WIDTH;
    disp_drv.ver_res  = SCREEN_HEIGHT;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type    = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touchpad_read;
    lv_indev_drv_register(&indev_drv);
    Serial.println("[BOOT] LVGL drivers registered.");

    // 5. Initialize UI (boots into professional Welcome screen)
    g_lvglMutex = xSemaphoreCreateMutex();
    ui_init();
    s_splashStartMs = millis();
    Serial.println("[BOOT] LVGL UI initialized. Starting tasks...");

    // 6. Start FreeRTOS tasks: GUI flush on Core 1, background LED/LDR/Wi-Fi on Core 0
    xTaskCreatePinnedToCore(gui_task, "lvgl_gui_task", 8192, NULL, 3, NULL, 1);
    hw_start_background_task();
}

void loop() {
    // Arduino loop unused; work is cleanly separated into FreeRTOS tasks
    vTaskDelay(pdMS_TO_TICKS(1000));
}

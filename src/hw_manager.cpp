#include "hw_manager.h"
#include "app_state.h"
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include <math.h>

// Board pins from hardware specification
static const uint8_t PIN_BACKLIGHT = 27;
static const uint8_t PIN_LDR       = 34; // ADC1_CH6 input-only
static const uint8_t PIN_LED_G     = 4;  // Active-LOW Green RGB LED
static const uint8_t PIN_LED_B     = 16; // Active-LOW Blue RGB LED
static const uint8_t PIN_LED_R     = 17; // Active-LOW Red RGB LED

// LEDC PWM channels
static const uint8_t PWM_CH_BL     = 0;
static const uint8_t PWM_CH_LED_G  = 1;

// Shared raw touch sample updated from LVGL touch read
static volatile uint16_t s_lastRawX   = 0;
static volatile uint16_t s_lastRawY   = 0;
static volatile bool     s_lastPressed = false;

static volatile bool s_reqWifiScan     = false;
static volatile bool s_reqWifiConnect  = false;
static volatile bool s_reqLicenseFetch = false;
static char          s_pendingSsid[33] = {0};
static char          s_pendingPass[65] = {0};

static float s_smoothedBrightness = 85.0f;

static void apply_backlight_pct(uint8_t pct) {
    pct = constrain(pct, 5, 100);
    g_runtime.activeBrightness = pct;
    uint32_t duty = map(pct, 0, 100, 0, 255);
    ledcWrite(PWM_CH_BL, duty);
}

void hw_init_early(void) {
    // Turn off unused Red/Blue LED channels (active-LOW => HIGH = OFF)
    pinMode(PIN_LED_R, OUTPUT);
    digitalWrite(PIN_LED_R, HIGH);
    pinMode(PIN_LED_B, OUTPUT);
    digitalWrite(PIN_LED_B, HIGH);

    // Green LED PWM (active-LOW)
    ledcSetup(PWM_CH_LED_G, 5000, 8);
    ledcAttachPin(PIN_LED_G, PWM_CH_LED_G);
    ledcWrite(PWM_CH_LED_G, 255); // OFF initially

    // Backlight PWM on IO27
    ledcSetup(PWM_CH_BL, 5000, 8);
    ledcAttachPin(PIN_BACKLIGHT, PWM_CH_BL);
    s_smoothedBrightness = g_settings.manualBrightness;
    apply_backlight_pct(g_settings.manualBrightness);

    // LDR ADC setup
    analogReadResolution(12);
    pinMode(PIN_LDR, INPUT);

    // Derive Device Serial Number from Wi-Fi MAC address
    WiFi.mode(WIFI_STA);
    uint8_t mac[6] = {0};
    WiFi.macAddress(mac);
    snprintf(g_runtime.serialNumber, sizeof(g_runtime.serialNumber),
             "AL-%02X%02X%02X%02X%02X%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    hw_apply_hostname_and_ntp();

    // Auto-connect if Wi-Fi credentials exist in NVS
    if (strlen(g_settings.wifiSsid) > 0) {
        WiFi.begin(g_settings.wifiSsid, g_settings.wifiPass);
    }
}

void hw_apply_hostname_and_ntp(void) {
    if (strlen(g_settings.hostname) > 0) {
        WiFi.setHostname(g_settings.hostname);
    }
    configTime(2 * 3600, 0, "pool.ntp.org", "time.nist.gov");
}

void hw_request_wifi_scan(void) {
    if (!g_runtime.wifiScanInProgress) {
        g_runtime.wifiScanDone = false;
        s_reqWifiScan = true;
    }
}

void hw_connect_wifi(const char *ssid, const char *pass) {
    strlcpy(s_pendingSsid, ssid ? ssid : "", sizeof(s_pendingSsid));
    strlcpy(s_pendingPass, pass ? pass : "", sizeof(s_pendingPass));
    s_reqWifiConnect = true;
}

void hw_request_license_fetch(void) {
    if (!g_runtime.licenseFetching) {
        g_runtime.licenseFetchProgress = 0;
        g_runtime.licenseFetching = true;
        strlcpy(g_runtime.licenseStatusMsg, "Connecting...", sizeof(g_runtime.licenseStatusMsg));
        s_reqLicenseFetch = true;
    }
}

void hw_update_raw_touch_sample(uint16_t raw_x, uint16_t raw_y, bool pressed) {
    s_lastRawX    = raw_x;
    s_lastRawY    = raw_y;
    s_lastPressed = pressed;
}

void hw_get_raw_touch(uint16_t *raw_x, uint16_t *raw_y, bool *pressed) {
    if (raw_x)   *raw_x   = s_lastRawX;
    if (raw_y)   *raw_y   = s_lastRawY;
    if (pressed) *pressed = s_lastPressed;
}

void hw_get_formatted_datetime(char *buf, uint32_t buf_len) {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 0) && timeinfo.tm_year > (2020 - 1900)) {
        if (g_settings.use12Hour) {
            strftime(buf, buf_len, "%d %b %I:%M %p", &timeinfo);
        } else {
            strftime(buf, buf_len, "%d %b %H:%M", &timeinfo);
        }
    } else {
        // Fallback uptime clock before NTP syncs
        uint32_t sec = millis() / 1000;
        uint32_t hrs = (18 + (sec / 3600)) % 24;
        uint32_t mins = (30 + ((sec % 3600) / 60)) % 60;
        if (g_settings.use12Hour) {
            uint32_t h12 = hrs % 12;
            if (h12 == 0) h12 = 12;
            snprintf(buf, buf_len, "03 Dec %02lu:%02lu %s",
                     (unsigned long)h12, (unsigned long)mins, hrs >= 12 ? "PM" : "AM");
        } else {
            snprintf(buf, buf_len, "03 Dec %02lu:%02lu",
                     (unsigned long)hrs, (unsigned long)mins);
        }
    }
}

// Smooth slow double-beat heart-rate curve for Green LED (active-LOW PWM)
static void update_green_led_heartbeat(uint32_t now_ms) {
    // 2400 ms cycle (~25 slow calm beats/min, gentle ambient heartbeat)
    float phase = (float)(now_ms % 2400) / 2400.0f;
    float intensity = 0.04f; // subtle baseline glow

    // Primary beat (lub)
    if (phase < 0.16f) {
        intensity += 0.90f * sinf((phase / 0.16f) * 3.14159f);
    }
    // Secondary beat (dub)
    else if (phase >= 0.20f && phase < 0.34f) {
        intensity += 0.55f * sinf(((phase - 0.20f) / 0.14f) * 3.14159f);
    }

    if (intensity > 1.0f) intensity = 1.0f;
    // Active-LOW: 255 = OFF, 0 = Full ON
    uint32_t duty = (uint32_t)(255.0f * (1.0f - intensity));
    ledcWrite(PWM_CH_LED_G, duty);
}

static void update_ldr_and_brightness(void) {
    g_runtime.ldrRaw = analogRead(PIN_LDR);
    if (g_settings.autoDimming) {
        // On CYD/HW-950, lower LDR ADC value = brighter ambient light, higher = darker
        float target = map(constrain((int)g_runtime.ldrRaw, 150, 3600), 150, 3600, 100, 18);
        s_smoothedBrightness = s_smoothedBrightness * 0.88f + target * 0.12f;
        apply_backlight_pct((uint8_t)s_smoothedBrightness);
    } else {
        s_smoothedBrightness = g_settings.manualBrightness;
        apply_backlight_pct(g_settings.manualBrightness);
    }
}

static void hw_background_task(void *pvParameters) {
    uint32_t lastSensorMs = 0;

    for (;;) {
        uint32_t now = millis();

        // 1. Slow Green LED Heartbeat PWM
        update_green_led_heartbeat(now);

        // 2. LDR Auto-Dimming / Manual Backlight & Wi-Fi Status (every 100 ms)
        if (now - lastSensorMs >= 100) {
            lastSensorMs = now;
            update_ldr_and_brightness();

            bool conn = (WiFi.status() == WL_CONNECTED);
            g_runtime.wifiConnected = conn;
            if (conn) {
                strlcpy(g_runtime.wifiIp, WiFi.localIP().toString().c_str(), sizeof(g_runtime.wifiIp));
                g_runtime.wifiRssi = WiFi.RSSI();
            } else {
                strlcpy(g_runtime.wifiIp, "Disconnected", sizeof(g_runtime.wifiIp));
                g_runtime.wifiRssi = -100;
            }
        }

        // 3. Handle async Wi-Fi connect request
        if (s_reqWifiConnect) {
            s_reqWifiConnect = false;
            WiFi.disconnect();
            hw_apply_hostname_and_ntp();
            WiFi.begin(s_pendingSsid, s_pendingPass);
        }

        // 4. Handle async Wi-Fi scan request
        if (s_reqWifiScan) {
            s_reqWifiScan = false;
            g_runtime.wifiScanInProgress = true;
            WiFi.scanDelete();
            WiFi.scanNetworks(true); // async non-blocking scan
        }

        if (g_runtime.wifiScanInProgress) {
            int n = WiFi.scanComplete();
            if (n >= 0) {
                int count = min(n, 12);
                g_runtime.wifiScanCount = count;
                for (int i = 0; i < count; i++) {
                    strlcpy(g_runtime.wifiFoundSsids[i], WiFi.SSID(i).c_str(), 33);
                    g_runtime.wifiFoundRssi[i] = (int8_t)WiFi.RSSI(i);
                    g_runtime.wifiFoundOpen[i] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
                }
                WiFi.scanDelete();
                g_runtime.wifiScanInProgress = false;
                g_runtime.wifiScanDone = true;
            } else if (n == WIFI_SCAN_FAILED) {
                g_runtime.wifiScanCount = 0;
                g_runtime.wifiScanInProgress = false;
                g_runtime.wifiScanDone = true;
            }
        }

        // 5. Handle License Fetch with progress bar updates
        if (s_reqLicenseFetch) {
            s_reqLicenseFetch = false;
            for (int p = 10; p <= 40; p += 10) {
                g_runtime.licenseFetchProgress = p;
                vTaskDelay(pdMS_TO_TICKS(150));
            }

            if (WiFi.status() == WL_CONNECTED) {
                strlcpy(g_runtime.licenseStatusMsg, "Querying alilabs.net...", sizeof(g_runtime.licenseStatusMsg));
                HTTPClient http;
                String url = String("https://alilabs.net/api/license/verify?serial=") + g_runtime.serialNumber;
                http.begin(url);
                http.setTimeout(3000);
                int code = http.GET();
                g_runtime.licenseFetchProgress = 80;

                if (code == 200) {
                    String payload = http.getString();
                    strlcpy(g_settings.licenseKey, payload.substring(0, 32).c_str(), sizeof(g_settings.licenseKey));
                    g_settings.licenseValid = true;
                    app_settings_save();
                    strlcpy(g_runtime.licenseStatusMsg, "License Verified!", sizeof(g_runtime.licenseStatusMsg));
                } else {
                    // Server unreachable/endpoint not live yet -> keep device serial ready
                    snprintf(g_runtime.licenseStatusMsg, sizeof(g_runtime.licenseStatusMsg),
                             "Server HTTP %d (Trial)", code);
                }
                http.end();
            } else {
                strlcpy(g_runtime.licenseStatusMsg, "Wi-Fi Required to Fetch", sizeof(g_runtime.licenseStatusMsg));
            }

            g_runtime.licenseFetchProgress = 100;
            vTaskDelay(pdMS_TO_TICKS(250));
            g_runtime.licenseFetching = false;
        }

        vTaskDelay(pdMS_TO_TICKS(20)); // Yields CPU cleanly (idle/background friendly)
    }
}

void hw_start_background_task(void) {
    xTaskCreatePinnedToCore(
        hw_background_task,
        "hw_bg_task",
        4096,
        NULL,
        1,   // Low priority alongside idle so GUI flush is never starved
        NULL,
        0    // Core 0
    );
}

#ifndef APP_STATE_H
#define APP_STATE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FW_VERSION_STR "1.0.0"
#define FW_BUILD_STR   "031226-1105"

typedef enum {
    SYS_MODE_JACUZZI_ONLY = 0,
    SYS_MODE_POOL_ONLY    = 1,
    SYS_MODE_BOTH         = 2
} SystemMode;

typedef enum {
    SCALE_VILLA      = 0,
    SCALE_COMMERCIAL = 1
} ScaleMode;

typedef struct {
    char     facilityName[32];
    char     hostname[32];
    char     wifiSsid[33];
    char     wifiPass[65];
    uint8_t  systemMode;       // SystemMode
    uint8_t  scaleMode;        // ScaleMode
    bool     useFahrenheit;
    bool     use12Hour;
    bool     autoDimming;
    uint8_t  manualBrightness; // 10..100 %
    uint16_t touchXMin;
    uint16_t touchXMax;
    uint16_t touchYMin;
    uint16_t touchYMax;
    char     licenseKey[48];
    bool     licenseValid;
} AppSettings;

typedef struct {
    // Jacuzzi parameters (0-100% intensity for serial-ready PWM/VFD/Relay control)
    float    jacuzziCurrentTempC;
    float    jacuzziTargetTempC;
    bool     jacuzziHeaterOn;
    bool     jacuzziJetsOn;
    uint8_t  jacuzziJetsPct;     // 0..100
    bool     jacuzziWaveOn;
    uint8_t  jacuzziWavePct;     // 0..100
    bool     jacuzziBlowerOn;
    uint8_t  jacuzziBlowerPct;   // 0..100
    bool     jacuzziWaterfallOn;
    bool     jacuzziOzoneOn;

    // Pool parameters
    float    poolCurrentTempC;
    float    poolTargetTempC;
    bool     poolHeaterOn;
    bool     poolPumpOn;
    uint8_t  poolPumpPct;        // 0..100
    bool     poolWaveOn;
    uint8_t  poolWavePct;        // 0..100
    bool     poolSkimmerOn;
    bool     poolAuxPump2On;
    uint8_t  poolAuxPump2Pct;    // 0..100 (Commercial)

    // Sanitizer / Water Chemistry (Commercial & Villa)
    bool     sanitizerBoostOn;
    uint8_t  chlorinatorPct;     // 0..100
    bool     uvOzoneOn;
    bool     backwashOn;
    float    phValue;
    uint16_t orpMv;
    bool     waterLevelNormal;

    // Lighting
    bool     lightsOn;
    uint8_t  lightsBrightness;   // 0..100
    uint32_t lightsColorHex;     // 0xRRGGBB
    uint8_t  lightsMode;         // 0=Static, 1=Rainbow, 2=Relax, 3=Party

    // System / Network / Hardware status
    char     serialNumber[24];
    bool     wifiConnected;
    char     wifiIp[20];
    int8_t   wifiRssi;
    uint16_t ldrRaw;
    uint8_t  activeBrightness;

    // Wi-Fi scan results
    bool     wifiScanInProgress;
    bool     wifiScanDone;
    int      wifiScanCount;
    char     wifiFoundSsids[12][33];
    int8_t   wifiFoundRssi[12];
    bool     wifiFoundOpen[12];

    // Touch calibration live flag
    bool     calibratingTouch;

    // License fetch status
    bool     licenseFetching;
    uint8_t  licenseFetchProgress;
    char     licenseStatusMsg[48];
} AppRuntimeState;

extern AppSettings     g_settings;
extern AppRuntimeState g_runtime;

// NVS Settings API
void app_settings_load(void);
void app_settings_save(void);
void app_settings_reset_defaults(void);

// Hardware / Network API callable from GUI
void hw_request_wifi_scan(void);
void hw_connect_wifi(const char *ssid, const char *pass);
void hw_apply_hostname_and_ntp(void);
void hw_request_license_fetch(void);
void hw_get_raw_touch(uint16_t *raw_x, uint16_t *raw_y, bool *pressed);
void hw_get_formatted_datetime(char *buf, uint32_t buf_len);

// Temperature conversion helpers
float app_display_temp(float tempC);
const char *app_temp_unit_str(void);

#ifdef __cplusplus
}
#endif

#endif // APP_STATE_H

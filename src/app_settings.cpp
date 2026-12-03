#include "app_state.h"
#include <Preferences.h>
#include <string.h>

AppSettings     g_settings;
AppRuntimeState g_runtime;

static Preferences prefs;
static const char *NVS_NAMESPACE = "jaccuzi_cfg";

void app_settings_reset_defaults(void) {
    memset(&g_settings, 0, sizeof(g_settings));
    strlcpy(g_settings.facilityName, "VILLA JACUZZI", sizeof(g_settings.facilityName));
    strlcpy(g_settings.hostname, "alilabs-spa", sizeof(g_settings.hostname));
    g_settings.wifiSsid[0] = '\0';
    g_settings.wifiPass[0] = '\0';
    g_settings.systemMode       = SYS_MODE_BOTH;
    g_settings.scaleMode        = SCALE_VILLA;
    g_settings.useFahrenheit    = false;
    g_settings.use12Hour        = false;
    g_settings.autoDimming      = false;
    g_settings.manualBrightness = 85;
    g_settings.touchXMin        = 3800;
    g_settings.touchXMax        = 200;
    g_settings.touchYMin        = 240;
    g_settings.touchYMax        = 3800;
    strlcpy(g_settings.licenseKey, "TRIAL-MODE", sizeof(g_settings.licenseKey));
    g_settings.licenseValid     = false;
}

static void init_runtime_defaults(void) {
    memset(&g_runtime, 0, sizeof(g_runtime));
    g_runtime.jacuzziCurrentTempC = 38.5f;
    g_runtime.jacuzziTargetTempC  = 39.0f;
    g_runtime.jacuzziHeaterOn     = true;
    g_runtime.jacuzziJetsOn       = true;
    g_runtime.jacuzziJetsPct      = 50;
    g_runtime.jacuzziWaveOn       = false;
    g_runtime.jacuzziWavePct      = 40;
    g_runtime.jacuzziBlowerOn     = false;
    g_runtime.jacuzziBlowerPct    = 60;
    g_runtime.jacuzziWaterfallOn  = false;
    g_runtime.jacuzziOzoneOn      = true;

    g_runtime.poolCurrentTempC    = 28.0f;
    g_runtime.poolTargetTempC     = 29.0f;
    g_runtime.poolHeaterOn        = false;
    g_runtime.poolPumpOn          = true;
    g_runtime.poolPumpPct         = 65;
    g_runtime.poolWaveOn          = false;
    g_runtime.poolWavePct         = 50;
    g_runtime.poolSkimmerOn       = true;
    g_runtime.poolAuxPump2On      = false;
    g_runtime.poolAuxPump2Pct     = 0;

    g_runtime.sanitizerBoostOn    = false;
    g_runtime.chlorinatorPct      = 45;
    g_runtime.uvOzoneOn           = true;
    g_runtime.backwashOn          = false;
    g_runtime.phValue             = 7.3f;
    g_runtime.orpMv               = 710;
    g_runtime.waterLevelNormal    = true;

    g_runtime.lightsOn            = true;
    g_runtime.lightsBrightness    = 80;
    g_runtime.lightsColorHex      = 0x00D4FF;
    g_runtime.lightsMode          = 1; // Rainbow

    strlcpy(g_runtime.serialNumber, "AL-000000000000", sizeof(g_runtime.serialNumber));
    strlcpy(g_runtime.wifiIp, "0.0.0.0", sizeof(g_runtime.wifiIp));
    g_runtime.activeBrightness    = g_settings.manualBrightness;
    strlcpy(g_runtime.licenseStatusMsg,
            g_settings.licenseValid ? "Active License" : "Not Activated",
            sizeof(g_runtime.licenseStatusMsg));
}

void app_settings_load(void) {
    app_settings_reset_defaults();

    if (prefs.begin(NVS_NAMESPACE, true)) {
        String fn = prefs.getString("fac_name", g_settings.facilityName);
        strlcpy(g_settings.facilityName, fn.c_str(), sizeof(g_settings.facilityName));

        String hn = prefs.getString("hostname", g_settings.hostname);
        strlcpy(g_settings.hostname, hn.c_str(), sizeof(g_settings.hostname));

        String ssid = prefs.getString("wifi_ssid", "");
        strlcpy(g_settings.wifiSsid, ssid.c_str(), sizeof(g_settings.wifiSsid));

        String pass = prefs.getString("wifi_pass", "");
        strlcpy(g_settings.wifiPass, pass.c_str(), sizeof(g_settings.wifiPass));

        g_settings.systemMode       = prefs.getUChar("sys_mode", g_settings.systemMode);
        g_settings.scaleMode        = prefs.getUChar("scale_mode", g_settings.scaleMode);
        g_settings.useFahrenheit    = prefs.getBool("use_fahr", g_settings.useFahrenheit);
        g_settings.use12Hour        = prefs.getBool("use_12h", g_settings.use12Hour);
        g_settings.autoDimming      = prefs.getBool("auto_dim", g_settings.autoDimming);
        g_settings.manualBrightness = prefs.getUChar("man_bri", g_settings.manualBrightness);

        g_settings.touchXMin        = prefs.getUShort("t_xmin", g_settings.touchXMin);
        g_settings.touchXMax        = prefs.getUShort("t_xmax", g_settings.touchXMax);
        g_settings.touchYMin        = prefs.getUShort("t_ymin", g_settings.touchYMin);
        g_settings.touchYMax        = prefs.getUShort("t_ymax", g_settings.touchYMax);

        uint8_t cfgVer = prefs.getUChar("cfg_ver", 0);
        if (cfgVer < 2) {
            g_settings.touchXMin = 3800;
            g_settings.touchXMax = 200;
            g_settings.touchYMin = 240;
            g_settings.touchYMax = 3800;
        }

        String lic = prefs.getString("lic_key", g_settings.licenseKey);
        strlcpy(g_settings.licenseKey, lic.c_str(), sizeof(g_settings.licenseKey));
        g_settings.licenseValid     = prefs.getBool("lic_ok", g_settings.licenseValid);

        prefs.end();
    } else {
        // First boot: initialize NVS namespace with defaults
        app_settings_save();
    }

    if (g_settings.manualBrightness < 10 || g_settings.manualBrightness > 100) {
        g_settings.manualBrightness = 85;
    }
    if (g_settings.systemMode > SYS_MODE_BOTH) {
        g_settings.systemMode = SYS_MODE_BOTH;
    }

    init_runtime_defaults();
}

void app_settings_save(void) {
    if (prefs.begin(NVS_NAMESPACE, false)) {
        prefs.putString("fac_name", g_settings.facilityName);
        prefs.putString("hostname", g_settings.hostname);
        prefs.putString("wifi_ssid", g_settings.wifiSsid);
        prefs.putString("wifi_pass", g_settings.wifiPass);
        prefs.putUChar("sys_mode", g_settings.systemMode);
        prefs.putUChar("scale_mode", g_settings.scaleMode);
        prefs.putBool("use_fahr", g_settings.useFahrenheit);
        prefs.putBool("use_12h", g_settings.use12Hour);
        prefs.putBool("auto_dim", g_settings.autoDimming);
        prefs.putUChar("man_bri", g_settings.manualBrightness);
        prefs.putUShort("t_xmin", g_settings.touchXMin);
        prefs.putUShort("t_xmax", g_settings.touchXMax);
        prefs.putUShort("t_ymin", g_settings.touchYMin);
        prefs.putUShort("t_ymax", g_settings.touchYMax);
        prefs.putUChar("cfg_ver", 2);
        prefs.putString("lic_key", g_settings.licenseKey);
        prefs.putBool("lic_ok", g_settings.licenseValid);
        prefs.end();
    }
}

float app_display_temp(float tempC) {
    if (g_settings.useFahrenheit) {
        return (tempC * 9.0f / 5.0f) + 32.0f;
    }
    return tempC;
}

const char *app_temp_unit_str(void) {
    return g_settings.useFahrenheit ? "\xC2\xB0" "F" : "\xC2\xB0" "C";
}

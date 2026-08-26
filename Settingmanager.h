#pragma once
#include <Preferences.h>
#include "config.h"
 
// All runtime-configurable state lives here. Loaded once at boot, written
// back to NVS only on explicit save (not every loop — flash wear).
struct SaberSettings {
    uint8_t colorR = 0;
    uint8_t colorG = 120;
    uint8_t colorB = 255;
    uint8_t brightness = 180;      // 0-255, FastLED scale
    uint8_t volume = 70;           // 0-100, applied as a gain multiplier on PCM samples
    uint16_t ledsPerStrip = LEDS_PER_STRIP_DEFAULT;
    float gyroThreshold = GYRO_SWING_THRESHOLD_DPS;
    float accelThreshold = ACCEL_CLASH_THRESHOLD_G;
    bool flickerEnabled = true;
};
 
class SettingsManager {
public:
    void begin() {
        _prefs.begin("saber", false);
        load();
    }
 
    void load() {
        _settings.colorR = _prefs.getUChar("colorR", _settings.colorR);
        _settings.colorG = _prefs.getUChar("colorG", _settings.colorG);
        _settings.colorB = _prefs.getUChar("colorB", _settings.colorB);
        _settings.brightness = _prefs.getUChar("brightness", _settings.brightness);
        _settings.volume = _prefs.getUChar("volume", _settings.volume);
        _settings.ledsPerStrip = _prefs.getUShort("ledsPerStrip", _settings.ledsPerStrip);
        _settings.gyroThreshold = _prefs.getFloat("gyroThresh", _settings.gyroThreshold);
        _settings.accelThreshold = _prefs.getFloat("accelThresh", _settings.accelThreshold);
        _settings.flickerEnabled = _prefs.getBool("flicker", _settings.flickerEnabled);
 
        if (_settings.ledsPerStrip > LEDS_PER_STRIP_MAX || _settings.ledsPerStrip == 0) {
            _settings.ledsPerStrip = LEDS_PER_STRIP_DEFAULT; // guard against corrupt/garbage NVS values
        }
    }
 
    void save() {
        _prefs.putUChar("colorR", _settings.colorR);
        _prefs.putUChar("colorG", _settings.colorG);
        _prefs.putUChar("colorB", _settings.colorB);
        _prefs.putUChar("brightness", _settings.brightness);
        _prefs.putUChar("volume", _settings.volume);
        _prefs.putUShort("ledsPerStrip", _settings.ledsPerStrip);
        _prefs.putFloat("gyroThresh", _settings.gyroThreshold);
        _prefs.putFloat("accelThresh", _settings.accelThreshold);
        _prefs.putBool("flicker", _settings.flickerEnabled);
    }
 
    SaberSettings& get() { return _settings; }
 
private:
    Preferences _prefs;
    SaberSettings _settings;
};
 
extern SettingsManager Settings;
 

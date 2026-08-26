#pragma once
#include <FastLED.h>
#include "config.h"
#include "SettingsManager.h"
 
enum class BladeState { OFF, IGNITING, ON, RETRACTING, FLASH_CLASH };
 
class LedController {
public:
    void begin() {
        FastLED.addLeds<WS2812B, PIN_LED_STRIP1, GRB>(_strip1, LEDS_PER_STRIP_MAX);
        FastLED.addLeds<WS2812B, PIN_LED_STRIP2, GRB>(_strip2, LEDS_PER_STRIP_MAX);
        FastLED.setBrightness(Settings.get().brightness);
        // Current cap is a SOFTWARE limiter FastLED enforces via brightness scaling,
        // NOT a substitute for correctly rating your 5V supply and wiring. Set this
        // to whatever your PSU can actually deliver.
        FastLED.setMaxPowerInVoltsAndMilliamps(5, 4000);
        clearAll();
        FastLED.show();
    }
 
    void setState(BladeState s) { _state = s; _stateStartMs = millis(); }
    BladeState state() const { return _state; }
 
    // Called from the LED task at ~100Hz.
    void tick() {
        uint16_t count = Settings.get().ledsPerStrip;
        if (count > LEDS_PER_STRIP_MAX) count = LEDS_PER_STRIP_MAX;
        CRGB base = CRGB(Settings.get().colorR, Settings.get().colorG, Settings.get().colorB);
        uint32_t elapsed = millis() - _stateStartMs;
 
        switch (_state) {
            case BladeState::OFF:
                clearAll();
                break;
 
            case BladeState::IGNITING: {
                const uint32_t IGNITE_MS = 400;
                uint16_t lit = map(constrain(elapsed, 0, IGNITE_MS), 0, IGNITE_MS, 0, count);
                clearAll();
                for (uint16_t i = 0; i < lit; i++) { _strip1[i] = base; _strip2[i] = base; }
                if (elapsed >= IGNITE_MS) setState(BladeState::ON);
                break;
            }
 
            case BladeState::RETRACTING: {
                const uint32_t RETRACT_MS = 300;
                uint16_t lit = count - map(constrain(elapsed, 0, RETRACT_MS), 0, RETRACT_MS, 0, count);
                clearAll();
                for (uint16_t i = 0; i < lit; i++) { _strip1[i] = base; _strip2[i] = base; }
                if (elapsed >= RETRACT_MS) setState(BladeState::OFF);
                break;
            }
 
            case BladeState::ON: {
                for (uint16_t i = 0; i < count; i++) { _strip1[i] = base; _strip2[i] = base; }
                if (Settings.get().flickerEnabled) applyFlicker(count);
                break;
            }
 
            case BladeState::FLASH_CLASH: {
                const uint32_t FLASH_MS = 120;
                CRGB white = CRGB(255, 255, 255);
                for (uint16_t i = 0; i < count; i++) { _strip1[i] = white; _strip2[i] = white; }
                if (elapsed >= FLASH_MS) setState(BladeState::ON);
                break;
            }
        }
        FastLED.setBrightness(Settings.get().brightness);
        FastLED.show();
    }
 
private:
    void clearAll() {
        fill_solid(_strip1, LEDS_PER_STRIP_MAX, CRGB::Black);
        fill_solid(_strip2, LEDS_PER_STRIP_MAX, CRGB::Black);
    }
 
    // Cheap per-frame brightness jitter on a couple of pixels to fake a plasma
    // flicker. Not a physically motivated effect, just a visual trick.
    void applyFlicker(uint16_t count) {
        if (count == 0) return;
        uint16_t i = random16(count);
        uint8_t dim = random8(180, 255);
        _strip1[i].nscale8(dim);
        _strip2[i].nscale8(dim);
    }
 
    CRGB _strip1[LEDS_PER_STRIP_MAX];
    CRGB _strip2[LEDS_PER_STRIP_MAX];
    BladeState _state = BladeState::OFF;
    uint32_t _stateStartMs = 0;
};
 
extern LedController Blade;
 

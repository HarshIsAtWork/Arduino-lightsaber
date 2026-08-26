#pragma once
#include <Arduino.h>
 
// ---------------------------------------------------------------------------
// PIN MAP — chosen to avoid strapping pins (GPIO2, GPIO8, GPIO9 on C3).
// Verify against YOUR specific board silkscreen before wiring — clone boards
// remap pins inconsistently.
// ---------------------------------------------------------------------------
#define PIN_LED_STRIP1      4
#define PIN_LED_STRIP2      5
#define PIN_I2C_SDA         6
#define PIN_I2C_SCL         7
#define PIN_I2S_BCLK        10
#define PIN_I2S_LRC         20
#define PIN_I2S_DOUT        21
#define PIN_BUTTON          3   // ignition button, wired to GND, uses INPUT_PULLUP
#define PIN_BATTERY_ADC     0   // resistor divider from battery+ to GND, midpoint here
 
// ---------------------------------------------------------------------------
// LED CONFIG
// ---------------------------------------------------------------------------
// Assumed 1m blade, 60 LEDs/m, one strip each side of the blade core.
// Override via web config at runtime (LedController reads from Settings).
#define LEDS_PER_STRIP_DEFAULT   60
#define LEDS_PER_STRIP_MAX       144   // hard ceiling for buffer allocation — must be >= anything the web UI can set
 
// ---------------------------------------------------------------------------
// AUDIO CONFIG
// ---------------------------------------------------------------------------
// Files are raw PCM, NOT compressed. 16-bit signed, mono, 16kHz.
// Convert with: ffmpeg -i in.wav -ar 16000 -ac 1 -sample_fmt s16 out.wav
#define AUDIO_SAMPLE_RATE   16000
#define AUDIO_BITS          16
#define AUDIO_CHANNELS      1
#define I2S_DMA_BUF_COUNT   6
#define I2S_DMA_BUF_LEN     512
 
#define FILE_HUM        "/audio/hum.wav"
#define FILE_POWERON    "/audio/on.wav"
#define FILE_POWEROFF   "/audio/off.wav"
#define FILE_SWING1     "/audio/swing1.wav"
#define FILE_SWING2     "/audio/swing2.wav"
#define FILE_CLASH1     "/audio/clash1.wav"
#define FILE_CLASH2     "/audio/clash2.wav"
 
// ---------------------------------------------------------------------------
// MOTION THRESHOLDS — these WILL need tuning per unit. Start conservative,
// tighten after testing with the actual assembled saber (weight distribution
// changes the swing signature a lot).
// ---------------------------------------------------------------------------
#define GYRO_SWING_THRESHOLD_DPS   250.0f   // deg/s magnitude to call it a "swing"
#define ACCEL_CLASH_THRESHOLD_G    3.0f     // g of jerk to call it a "clash"
#define MOTION_POLL_HZ             200
#define MOTION_EVENT_COOLDOWN_MS   150      // debounce so one swing doesn't fire 10 events
 
// ---------------------------------------------------------------------------
// WIFI / WEB
// ---------------------------------------------------------------------------
#define WIFI_AP_SSID        "Lightsaber-Config"
#define WIFI_AP_PASSWORD    "ignite123"   // change this — WPA2 minimum is 8 chars
#define WEB_SERVER_PORT     80
 
// ---------------------------------------------------------------------------
// TASK PRIORITIES (higher = more important). Single core (core 0) —
// this is cooperative scheduling between priorities, not real parallelism.
// ---------------------------------------------------------------------------
#define PRIORITY_AUDIO   3
#define PRIORITY_MOTION  2
#define PRIORITY_LED     2
#define STACK_AUDIO      4096
#define STACK_MOTION     3072
#define STACK_LED        4096
 
// Event types passed between tasks via FreeRTOS queue
enum class SaberEvent : uint8_t {
    IGNITE,
    RETRACT,
    SWING,
    CLASH
};
 

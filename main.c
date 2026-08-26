#include <Arduino.h>
#include <LittleFS.h>
#include "config.h"
#include "SettingsManager.h"
#include "LedController.h"
#include "MotionSensor.h"
#include "AudioPlayer.h"
#include "WebInterface.h"
 
// Global instances (declared extern in their headers)
SettingsManager Settings;
LedController Blade;
MotionSensor Motion;
AudioPlayer Audio;
WebInterface Web;
 
static QueueHandle_t eventQueue;
static bool bladeIgnited = false;
 
// ---------------------------------------------------------------------------
// Button task: polls a physical push button, debounced, toggles blade state.
// Not interrupt-driven — MPU polling task and this run at similar frequency,
// polling is simpler here and the button isn't latency-critical.
// ---------------------------------------------------------------------------
void buttonTask(void *param) {
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    bool lastState = HIGH;
    uint32_t lastChangeMs = 0;
    for (;;) {
        bool current = digitalRead(PIN_BUTTON);
        if (current != lastState && millis() - lastChangeMs > 50) {
            lastChangeMs = millis();
            lastState = current;
            if (current == LOW) { // pressed
                SaberEvent ev = bladeIgnited ? SaberEvent::RETRACT : SaberEvent::IGNITE;
                bladeIgnited = !bladeIgnited;
                xQueueSend(eventQueue, &ev, 0);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
 
// ---------------------------------------------------------------------------
// Motion task: polls MPU6050 at MOTION_POLL_HZ, pushes SWING/CLASH events.
// ---------------------------------------------------------------------------
void motionTask(void *param) {
    const TickType_t period = pdMS_TO_TICKS(1000 / MOTION_POLL_HZ);
    for (;;) {
        if (bladeIgnited) {
            SaberEvent ev;
            if (Motion.poll(ev)) {
                xQueueSend(eventQueue, &ev, 0);
            }
        }
        vTaskDelay(period);
    }
}
 
// ---------------------------------------------------------------------------
// LED task: drives the blade state machine at a steady rate independent of
// audio/motion timing.
// ---------------------------------------------------------------------------
void ledTask(void *param) {
    const TickType_t period = pdMS_TO_TICKS(10); // ~100Hz target; actual rate limited by FastLED.show() time
    for (;;) {
        Blade.tick();
        vTaskDelay(period);
    }
}
 
// ---------------------------------------------------------------------------
// Audio task: owns the I2S peripheral exclusively. Consumes events from the
// same queue the other tasks feed. This task is the only place that calls
// Audio.loopHum() / Audio.playOneShot() — I2S is not thread-safe to call
// from multiple tasks concurrently.
// ---------------------------------------------------------------------------
void audioTask(void *param) {
    SaberEvent ev;
    for (;;) {
        if (xQueueReceive(eventQueue, &ev, portMAX_DELAY) == pdTRUE) {
            switch (ev) {
                case SaberEvent::IGNITE:
                    Blade.setState(BladeState::IGNITING);
                    Audio.playOneShot(FILE_POWERON);
                    Audio._humActive = true;
                    Audio._oneShotPending = false;
                    Audio.loopHum(); // blocks here until _humActive goes false or a one-shot preempts
                    break;
 
                case SaberEvent::RETRACT:
                    Audio._humActive = false;
                    Audio._oneShotPending = true; // breaks loopHum's while condition
                    Blade.setState(BladeState::RETRACTING);
                    Audio.playOneShot(FILE_POWEROFF);
                    break;
 
                case SaberEvent::SWING:
                    if (bladeIgnited) {
                        Audio._oneShotPending = true;
                        Audio.playOneShot((millis() % 2 == 0) ? FILE_SWING1 : FILE_SWING2);
                        Audio._oneShotPending = false;
                        if (Audio._humActive) Audio.loopHum(); // resume hum loop
                    }
                    break;
 
                case SaberEvent::CLASH:
                    if (bladeIgnited) {
                        Blade.setState(BladeState::FLASH_CLASH);
                        Audio._oneShotPending = true;
                        Audio.playOneShot((millis() % 2 == 0) ? FILE_CLASH1 : FILE_CLASH2);
                        Audio._oneShotPending = false;
                        if (Audio._humActive) Audio.loopHum();
                    }
                    break;
            }
        }
    }
}
 
// Callbacks for the web UI's manual ignite/retract buttons — funnel through
// the same queue so behavior is identical to the physical button.
void webIgniteCallback() {
    if (!bladeIgnited) {
        bladeIgnited = true;
        SaberEvent ev = SaberEvent::IGNITE;
        xQueueSend(eventQueue, &ev, 0);
    }
}
void webRetractCallback() {
    if (bladeIgnited) {
        bladeIgnited = false;
        SaberEvent ev = SaberEvent::RETRACT;
        xQueueSend(eventQueue, &ev, 0);
    }
}
 
void setup() {
    Serial.begin(115200);
 
    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS mount failed — check partitions.csv matches your flash size, "
                        "and that you've actually uploaded the filesystem image (not just firmware).");
    }
 
    Settings.begin();
    Blade.begin();
 
    if (!Motion.begin()) {
        Serial.println("MPU6050 not found. Check wiring on SDA=GPIO6 SCL=GPIO7, and that "
                        "AD0 is tied to GND (address 0x68) or 3.3V (0x69) consistently with "
                        "Adafruit_MPU6050's default scan.");
        // Deliberately not halting — you can still ignite/retract via button
        // and web UI, you just lose swing/clash detection. A dead MPU
        // shouldn't brick the whole prop.
    }
 
    if (!Audio.begin()) {
        Serial.println("I2S init failed.");
    }
 
    eventQueue = xQueueCreate(8, sizeof(SaberEvent));
 
    Web.onIgnite(webIgniteCallback);
    Web.onRetract(webRetractCallback);
    Web.begin();
 
    xTaskCreate(buttonTask, "button", 2048, NULL, 1, NULL);
    xTaskCreate(motionTask, "motion", STACK_MOTION, NULL, PRIORITY_MOTION, NULL);
    xTaskCreate(ledTask, "led", STACK_LED, NULL, PRIORITY_LED, NULL);
    xTaskCreate(audioTask, "audio", STACK_AUDIO, NULL, PRIORITY_AUDIO, NULL);
 
    Serial.println("Lightsaber ready. Connect to WiFi AP to configure.");
}
 
void loop() {
    // Everything happens in FreeRTOS tasks. This is intentionally empty —
    // don't put anything blocking here, it steals scheduler time from
    // the async web server's underlying task on the same core.
    vTaskDelay(pdMS_TO_TICKS(1000));
}

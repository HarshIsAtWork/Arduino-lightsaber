# ⚔️ ESP32-C3 Lightsaber

A fully-featured DIY lightsaber built around the **ESP32-C3 SuperMini**.

This isn't just an LED strip with a button. It combines addressable LEDs, motion sensing, audio, persistent configuration, and a built-in Wi-Fi web interface to create a proper interactive lightsaber.

## Features

* ⚡ **ESP32-C3 SuperMini** controller
* 🌈 Dual **WS2812B LED strips** for the blade
* 🔥 Smooth blade ignition and retraction effects
* ✨ Realistic blade flicker
* 💥 Motion-based **swing and clash detection**
* 🔊 I2S digital audio output
* 🎵 Ignition, retraction, hum, swing and clash sounds
* 📱 Built-in Wi-Fi configuration interface
* 🎨 Custom blade color
* 🔆 Adjustable brightness
* 🔊 Adjustable volume
* 🌀 Adjustable motion sensitivity
* 💾 Settings stored in ESP32 NVS
* 📁 Audio and web interface stored on **LittleFS**
* 🧵 Uses **FreeRTOS tasks** to keep LED, audio, motion and input handling separate

The blade controller drives two WS2812B strips independently while keeping their effects synchronized. Ignition takes roughly 400 ms, retraction roughly 300 ms, and clashes produce a short full-white flash.

## Hardware

### Main Controller

**ESP32-C3 SuperMini**

The ESP32-C3 provides enough processing power and peripherals to handle the LED effects, MPU6050, I2S audio and Wi-Fi interface simultaneously.

### Sensors & Outputs

* **2× WS2812B LED strips**
* **MPU6050** accelerometer/gyroscope
* **I2S amplifier / DAC**
* Speaker
* Physical ignition button
* Battery voltage sensing

The default configuration assumes a 1 m blade using 60 LEDs/m, with one LED strip on each side of the blade core. The firmware supports up to 144 LEDs per strip.

## Pinout

| Function        | ESP32-C3 GPIO |
| --------------- | ------------: |
| LED Strip 1     |        GPIO 4 |
| LED Strip 2     |        GPIO 5 |
| I²C SDA         |        GPIO 6 |
| I²C SCL         |        GPIO 7 |
| I²S BCLK        |       GPIO 10 |
| I²S LRC / WS    |       GPIO 20 |
| I²S DOUT        |       GPIO 21 |
| Ignition Button |        GPIO 3 |
| Battery ADC     |        GPIO 0 |

GPIO 2, 8 and 9 are deliberately avoided because they are ESP32-C3 strapping pins. Always verify the pin mapping against the exact SuperMini board being used.

## Motion Detection

The MPU6050 is sampled at **200 Hz**.

The saber detects two different motion events:

### Swing

Detected from gyroscope magnitude.

Default threshold:

`250 °/s`

### Clash

Detected from acceleration deviation from the 1 g gravity baseline.

Default threshold:

`3 g`

Clashes are checked before swings because a hard impact will usually also exceed the swing threshold. A cooldown prevents a single movement from generating a ridiculous chain of events.

## Audio

Audio is handled through the ESP32-C3's I2S peripheral.

The firmware expects:

* PCM WAV
* 16-bit signed
* Mono
* 16 kHz

Supported sounds include:

```text
audio/
├── hum.wav
├── on.wav
├── off.wav
├── swing1.wav
├── swing2.wav
├── clash1.wav
└── clash2.wav
```

Swing and clash sounds are selected between two variants to give the effects some variation rather than playing the exact same sound every time.

For converting audio:

```bash
ffmpeg -i input.wav -ar 16000 -ac 1 -sample_fmt s16 output.wav
```

## Wi-Fi Configuration

The lightsaber creates its **own Wi-Fi access point**.

Default network:

```text
SSID:      Lightsaber-Config
Password:  ignite123
```

Connect to the network from a phone or computer and open the saber's web interface.

No internet connection is required.

The web interface allows configuration of:

* Blade color
* Brightness
* Volume
* LED count
* Swing sensitivity
* Clash sensitivity
* Flicker
* Manual ignition
* Manual retraction

Configuration is saved to the ESP32's NVS, so settings survive power cycles.

> **Change the default Wi-Fi password before deploying the saber.**

## Software Architecture

The firmware is split into independent components:

```text
ESP32-C3
│
├── Button Task
│   └── Ignition / retraction
│
├── Motion Task
│   └── MPU6050 → swing / clash events
│
├── LED Task
│   └── Blade animation
│
├── Audio Task
│   └── I2S playback
│
└── Web Interface
    └── Wi-Fi configuration
```

Events are passed between the different parts of the firmware through a **FreeRTOS queue**.

This keeps the audio, motion detection and LED animation from stepping on each other's toes.

## Blade States

The LED controller uses five states:

```text
OFF
 │
 └── IGNITE ──> ON
                  │
                  ├── SWING
                  │
                  └── CLASH
                       │
                       └── FLASH_CLASH
                  │
                  └── RETRACT
                         │
                         ▼
                        OFF
```

The blade currently supports:

* Progressive ignition
* Progressive retraction
* Constant illuminated blade
* Plasma-style flicker
* White clash flash

## Libraries

The project uses:

* **FastLED**
* **Adafruit MPU6050**
* **Adafruit Unified Sensor**
* **ESPAsyncWebServer**
* **ArduinoJson**
* ESP32 `LittleFS`
* ESP32 `Preferences`

## Getting Started

1. Install the **ESP32 Arduino core**.
2. Select the appropriate **ESP32-C3 SuperMini** board.
3. Install the required libraries.
4. Flash the firmware.
5. Upload the LittleFS filesystem containing the web interface and audio files.
6. Power up the saber.
7. Connect to `Lightsaber-Config`.
8. Open the web interface.
9. Configure the blade.
10. Ignite.

The firmware can still operate the blade if the MPU6050 isn't detected; you simply lose swing and clash detection.

## Project Structure

```text
Arduino-lightsaber/
│
├── main.c
├── config.h
├── LedController.h
├── Motionsensor.h
├── Audioplayer.h
├── Settingmanager.h
├── Webinterface.h
│
└── WebServer/
    └── Web interface
```

## ⚠️ Hardware Notes

WS2812B strips can draw a **lot** of current.

The firmware includes a software power limit, but that does **not** replace correctly sizing:

* Battery
* 5 V regulator
* Wiring
* Connectors
* Protection circuitry

Do not design the power system around the assumption that the software current limiter makes an undersized power supply safe.

## Roadmap

Possible future additions:

* Motion-dependent swing sound selection
* More swing and clash samples
* Advanced blade effects
* Multiple blade profiles
* Power/battery monitoring in the web UI
* More sophisticated motion filtering
* Configurable ignition/retraction animations
* Bluetooth configuration
* Gyroscope-based directional effects

---

### Built with

**ESP32-C3 + WS2812B + MPU6050 + I2S + FreeRTOS + an unreasonable desire to own a glowing sword.**

[GitHub Repository](https://github.com/HarshIsAtWork/Arduino-lightsaber)

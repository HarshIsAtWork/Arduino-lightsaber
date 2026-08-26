#pragma once
#include <driver/i2s.h>
#include <LittleFS.h>
#include "config.h"
#include "SettingsManager.h"
 
// Minimal WAV parser — assumes canonical 44-byte header, PCM, mono, 16-bit.
// Does NOT handle extra chunks (LIST, fact, etc) before 'data'. If ffmpeg
// output doesn't play, run `ffmpeg -i out.wav -acodec pcm_s16le -ar 16000
// -ac 1 -f wav clean.wav` to force a plain header.
struct WavHandle {
    File file;
    uint32_t dataStart = 0;
    uint32_t dataSize = 0;
    bool valid = false;
};
 
class AudioPlayer {
public:
    bool begin() {
        i2s_config_t cfg = {
            .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
            .sample_rate = AUDIO_SAMPLE_RATE,
            .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
            .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
            .communication_format = I2S_COMM_FORMAT_STAND_I2S,
            .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
            .dma_buf_count = I2S_DMA_BUF_COUNT,
            .dma_buf_len = I2S_DMA_BUF_LEN,
            .use_apll = false,
            .tx_desc_auto_clear = true
        };
        if (i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL) != ESP_OK) return false;
 
        i2s_pin_config_t pins = {
            .bck_io_num = PIN_I2S_BCLK,
            .ws_io_num = PIN_I2S_LRC,
            .data_out_num = PIN_I2S_DOUT,
            .data_in_num = I2S_PIN_NO_CHANGE
        };
        if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) return false;
 
        i2s_zero_dma_buffer(I2S_NUM_0);
        return true;
    }
 
    // Called once from AudioTask after ignition. Loops until stopOneShot()
    // or a new one-shot preempts it. Blocking within the audio task by
    // design — that task does nothing else.
    void loopHum() {
        WavHandle hum = openWav(FILE_HUM);
        if (!hum.valid) return; // missing file — silently no-op, don't crash the saber over a sound file
        while (!_oneShotPending && _humActive) {
            hum.file.seek(hum.dataStart);
            uint32_t remaining = hum.dataSize;
            uint8_t buf[I2S_DMA_BUF_LEN];
            while (remaining > 0 && !_oneShotPending && _humActive) {
                size_t toRead = min((uint32_t)sizeof(buf), remaining);
                size_t got = hum.file.read(buf, toRead);
                if (got == 0) break;
                applyVolume(buf, got);
                size_t written;
                i2s_write(I2S_NUM_0, buf, got, &written, portMAX_DELAY);
                remaining -= got;
            }
        }
        hum.file.close();
    }
 
    void playOneShot(const char *path) {
        WavHandle w = openWav(path);
        if (!w.valid) return;
        uint32_t remaining = w.dataSize;
        uint8_t buf[I2S_DMA_BUF_LEN];
        while (remaining > 0) {
            size_t toRead = min((uint32_t)sizeof(buf), remaining);
            size_t got = w.file.read(buf, toRead);
            if (got == 0) break;
            applyVolume(buf, got);
            size_t written;
            i2s_write(I2S_NUM_0, buf, got, &written, portMAX_DELAY);
            remaining -= got;
        }
        w.file.close();
    }
 
    // Flags consumed by the AudioTask loop in main.cpp — see that file for
    // how ignite/retract/swing/clash map onto these.
    volatile bool _humActive = false;
    volatile bool _oneShotPending = false;
 
private:
    WavHandle openWav(const char *path) {
        WavHandle w;
        w.file = LittleFS.open(path, "r");
        if (!w.file) return w;
 
        uint8_t header[44];
        if (w.file.read(header, 44) != 44) { w.file.close(); return w; }
        // Trust the header blindly on sample rate/bit depth — we control the
        // asset pipeline (ffmpeg command above), so we don't re-validate
        // every field. If you accept user-uploaded audio via the web UI,
        // ADD VALIDATION HERE before shipping that.
        uint32_t dataSize;
        memcpy(&dataSize, &header[40], 4);
        w.dataStart = 44;
        w.dataSize = dataSize;
        w.valid = true;
        return w;
    }
 
    void applyVolume(uint8_t *buf, size_t len) {
        uint8_t vol = Settings.get().volume; // 0-100
        if (vol >= 100) return;
        int16_t *samples = (int16_t *)buf;
        size_t n = len / 2;
        for (size_t i = 0; i < n; i++) {
            samples[i] = (int16_t)((int32_t)samples[i] * vol / 100);
        }
    }
};
 
extern AudioPlayer Audio;
 

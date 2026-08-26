#pragma once
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include "config.h"
#include "SettingsManager.h"
 
class MotionSensor {
public:
    bool begin() {
        Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
        Wire.setClock(400000);
        if (!_mpu.begin()) {
            return false; // caller decides what to do — see main.cpp, this is treated as fatal-ish
        }
        _mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
        _mpu.setGyroRange(MPU6050_RANGE_500_DEG);
        _mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);
        return true;
    }
 
    // Returns SWING, CLASH, or a sentinel "no event" — caller filters.
    // NONE == 0xFF used as sentinel since SaberEvent has no explicit "none".
    bool poll(SaberEvent &outEvent) {
        sensors_event_t accel, gyro, temp;
        _mpu.getEvent(&accel, &gyro, &temp);
 
        float gyroMagDps = sqrtf(gyro.gyro.x * gyro.gyro.x +
                                  gyro.gyro.y * gyro.gyro.y +
                                  gyro.gyro.z * gyro.gyro.z) * RAD_TO_DEG;
 
        float accelMagG = sqrtf(accel.acceleration.x * accel.acceleration.x +
                                 accel.acceleration.y * accel.acceleration.y +
                                 accel.acceleration.z * accel.acceleration.z) / 9.80665f;
        // accelMagG includes the constant 1g of gravity — jerk detection below
        // looks at deviation from that baseline, not absolute magnitude.
        float accelJerkG = fabsf(accelMagG - 1.0f);
 
        uint32_t now = millis();
        if (now - _lastEventMs < MOTION_EVENT_COOLDOWN_MS) return false;
 
        // Clash checked first — a clash usually also blows past the swing
        // threshold, and clash is the more specific/rarer event.
        if (accelJerkG > Settings.get().accelThreshold) {
            outEvent = SaberEvent::CLASH;
            _lastEventMs = now;
            return true;
        }
        if (gyroMagDps > Settings.get().gyroThreshold) {
            outEvent = SaberEvent::SWING;
            _lastEventMs = now;
            return true;
        }
        return false;
    }
 
private:
    Adafruit_MPU6050 _mpu;
    uint32_t _lastEventMs = 0;
};
 
extern MotionSensor Motion;
 

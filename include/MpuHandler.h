#ifndef MPU_HANDLER_H
#define MPU_HANDLER_H

#include <MPU6050_light.h>
#include <Wire.h>
#include <Arduino.h>

// --- USER OPTION ---
#define USE_IMU true // Set to false to disable MPU6050 and save power
// -------------------

class MpuHandler {
public:
    MpuHandler();
    void begin();
    void update();
    bool isShaked();
    float getRoll();
    float getPitch();
    float getGyroX();
    float getGyroY();

private:
    #if USE_IMU
    MPU6050 _mpu;
    bool _initialized;
    bool _shaked;
    unsigned long _lastShakeTime;
    #endif
};

#endif

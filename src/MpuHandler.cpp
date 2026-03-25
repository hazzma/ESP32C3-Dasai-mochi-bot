#include "MpuHandler.h"

MpuHandler::MpuHandler() : 
#if USE_IMU
    _mpu(Wire)
#endif
{
    #if USE_IMU
    _initialized = false;
    _shaked = false;
    _lastShakeTime = 0;
    #endif
}

void MpuHandler::begin() {
    #if USE_IMU
    // library begin returns 0 on success
    byte status = _mpu.begin();
    
    if (status != 0) {
        Serial.print("[-] MPU6050 error: ");
        Serial.println(status);
        _initialized = false;
        return;
    }

    Serial.println("[+] MPU6050 Initialized. Calibrating...");
    // Minimal calibration to avoid long blocking
    _mpu.calcOffsets(); 
    Serial.println("[+] Calibration Done!");
    
    _initialized = true;
    #endif
}

void MpuHandler::update() {
    #if USE_IMU
    if (!_initialized) {
        static unsigned long lastRetry = 0;
        if (millis() - lastRetry > 5000) {
            begin();
            lastRetry = millis();
        }
        return;
    }

    _mpu.update();

    // Check for shake every 100ms
    static unsigned long lastCheck = 0;
    if (millis() - lastCheck > 100) {
        // MPU6050_light getAccX/Y/Z returns G's
        float ax = _mpu.getAccX();
        float ay = _mpu.getAccY();
        float az = _mpu.getAccZ();
        
        float magnitude = sqrt(ax*ax + ay*ay + az*az);
        
        // Threshold for shake in G's (18.0 m/s^2 was ~1.8G)
        if (magnitude > 1.8) { 
            Serial.print("!!! SHAKE DETECTED: ");
            Serial.println(magnitude);
            _shaked = true;
            _lastShakeTime = millis();
        }
        lastCheck = millis();
    }

    // Reset shake flag after 2 seconds
    if (_shaked && (millis() - _lastShakeTime > 2000)) {
        _shaked = false;
    }
    #endif
}

float MpuHandler::getRoll() {
    #if USE_IMU
    return _mpu.getAngleX(); // library calls it angleX for roll often
    #endif
    return 0;
}

float MpuHandler::getPitch() {
    #if USE_IMU
    return _mpu.getAngleY();
    #endif
    return 0;
}

float MpuHandler::getGyroX() {
    #if USE_IMU
    return _mpu.getGyroX();
    #endif
    return 0;
}

float MpuHandler::getGyroY() {
    #if USE_IMU
    return _mpu.getGyroY();
    #endif
    return 0;
}

bool MpuHandler::isShaked() {
    #if USE_IMU
    return _shaked;
    #endif
    return false;
}

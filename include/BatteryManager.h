#ifndef BATTERY_MANAGER_H
#define BATTERY_MANAGER_H

#include <Arduino.h>

#define PIN_BAT_ADC 0
#define PIN_CHRG 1

class BatteryManager {
public:
    BatteryManager();
    void begin();
    void update(); // Call this in main loop
    
    int getPercentage();
    bool isCharging();
    float getVoltage();

private:
    float _voltage;
    int _percentage;
    bool _charging;
    
    // For smoothing
    float _filteredVoltage;
    const float _alpha = 0.05; // Filter constant for smoothing (0.0 - 1.0)
    
    unsigned long _lastUpdate;
    const unsigned long _updateInterval = 1000; // Update every 1 second
    
    float readVoltage();
};

#endif

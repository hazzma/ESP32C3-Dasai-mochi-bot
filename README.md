# Mochi Bot ESP32-C3 Mini v1

A compact, expressive, and interactive robot based on the ESP32-C3 Super Mini. Mochi Bot features an OLED display with rich, non-blocking animations, dynamic eye-tracking using an MPU6050 IMU, and capacitive touch interaction.

![Mochi Bot Logo](https://via.placeholder.com/800x200?text=Mochi+Bot+ESP32-C3+v1)

## ✨ Features

- **Expressive Facial System:** 10+ emotional states (Neutral, Happy, Love, Dizzy, Angry, Surprise, Tired, Curious, Confused, Flirty).
- **Dynamic Eye Tracking:** Eyes react to physical movement and automatically return to center when the robot is still (Gyro-based delta movement).
- **Interactive Touch Responses:**
  - **Single Tap:** Regular interaction.
  - **Double Tap:** Mochi winks back at you.
  - **Triple Tap (Patting):** Triggers an excited surprise expression.
  - **Long Press (Petting):** Mochi blooms with happiness; hold for 3 seconds to trigger **Love Mode** (Heart eyes).
- **Smooth Animations:** High-performance, non-blocking graphics architecture (approx. 33 FPS) using the Adafruit SSD1306 & GFX libraries.
- **Power Optimized:** Runs at 20MHz CPU clock speed for extended battery life during idle operation.
- **Intelligent Battery Tracking:** Real-time percentage display with a charging animation and EMA (Exponential Moving Average) filtering for stable voltage readings.

## 🛠 Hardware Components

- **MCU:** ESP32-C3 Super Mini
- **Display:** 0.96" OLED SSD1306 (128x64) [SDA: GPIO 9, SCL: GPIO 8]
- **Sensor (IMU):** MPU6050 [I2C Address: 0x68]
- **Touch Sensor:** Capacitive Touch Module [GPIO 10]
- **Power Management:** 
  - Charging Detection: LTC4054 or similar on [GPIO 1]
  - Battery Voltage ADC: 220k/220k Voltage Divider on [GPIO 0]

## 🚀 Setup & Installation

This project is built using **PlatformIO**.

1. Clone this repository.
2. Open the project in VSCode with the PlatformIO extension installed.
3. The required libraries will be automatically downloaded:
   - `Adafruit SSD1306`
   - `Adafruit GFX Library`
   - `MPU6050_light`
4. Connect your ESP32-C3 and click **Upload**.

## 🔄 Late Updates (v1.0.1)

- **Gyro-Dynamic Eyes:** Replaced absolute tilt orientation with angular velocity tracking for a more "lively" feel.
- **RoboEyes Integration:** Borrowed logic concepts from the RoboEyes library for smoother transitions.
- **Autoblink & Glance:** Added randomized blinking and looking around during idle states to mimic lifelike behavior.
- **Touch Logic Overhaul:** Fine-tuned the touch sensor to differentiate between tapping and petting.

## 📜 License
This project is open-source. Feel free to use and modify it for your own mochi robots!

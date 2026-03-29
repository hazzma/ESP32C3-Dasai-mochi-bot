# ESP32C3 Dasai Mochi Bot 🤖✨

A premium, compact, and highly expressive desktop companion robot built on the **ESP32-C3 Super Mini** architecture. This project brings the "Dasai Mochi" aesthetic to life with fluid OLED animations, dynamic eye-tracking, and intelligent capacitive touch interactions.

---

## 🎨 Overview

**Mochi Bot** is not just a static display; it's an interactive desktop buddy. Featuring a sophisticated non-blocking animation engine and IMU-based motion awareness, Mochi responds to its environment and your touch in real-time, creating a sense of life and personality.

![Mochi Bot Hero](https://via.placeholder.com/1280x400?text=ESP32C3+Dasai+Mochi+Bot+v1.0)

---

## ✨ Features

- **🎭 Expressive Emotional Engine:** Supports over 10 unique emotional states including Neutral, Happy, Love, Dizzy, Angry, Surprise, Tired, Curious, Confused, and Flirty.
- **👁️ Dynamic Eye Tracking:** Powered by an MPU6050 IMU, Mochi's eyes follow physical movement and angular velocity, giving it a "lifelike" awareness of its surroundings.
- **💎 Premium Animations:** High-performance, 33+ FPS non-blocking graphics pipeline using `Adafruit_SSD1306` & `Adafruit_GFX`. Includes randomized blinking, glancing, and smooth state transitions.
- **👆 Interactive Touch Intelligence:**
  - **Single Tap:** Quick interaction/blink.
  - **Double Tap:** Mochi winks back!
  - **Patting (Triple+ Tap):** Triggers an excited, surprised state.
  - **Petting (Long Press):** Mochi blooms with happiness; hold for 3+ seconds to activate **Love Mode** (Heart eyes).
- **🔋 Intelligent Power & Battery:**
  - Ultra-low power mode at 20MHz during idle.
  - Real-time battery percentage with EMA filtering for stability.
  - Smooth charging animations when plugged in.

---

## 🛠️ Hardware Specifications

| Component | specification | Pins (ESP32-C3) |
| :--- | :--- | :--- |
| **MCU** | ESP32-C3 Super Mini | - |
| **Display** | 0.96" OLED SSD1306 (128x64) | SDA: GPIO 9, SCL: GPIO 8 |
| **IMU (Sensor)** | MPU6050 (Accelerometer/Gyroscope) | SDA: GPIO 9, SCL: GPIO 8 (I2C) |
| **Touch Sensor** | Capacitive Touch Module | GPIO 10 |
| **Battery ADC** | 220k/220k Voltage Divider | GPIO 0 |
| **Charging Sense** | LTC4054 or similar logic | GPIO 1 |

---

## 🚀 Installation & Setup

This project uses **PlatformIO** for development.

### 1. Prerequisite
- [Visual Studio Code](https://code.visualstudio.com/)
- [PlatformIO Extension](https://platformio.org/platformio-ide)

### 2. Getting Started
1. Clone the repository:
   ```bash
   git clone https://github.com/[YOUR_USERNAME]/ESP32C3-Dasai-mochi-bot.git
   ```
2. Open the folder in VSCode.
3. PlatformIO will automatically handle library dependencies:
   - `Adafruit SSD1306`
   - `Adafruit GFX Library`
   - `MPU6050_light`
   - `Adafruit Unified Sensor`
4. Connect your ESP32-C3 Super Mini via USB.
5. Click **Upload** (the arrow icon in the bottom status bar).

---

## 📜 Firmware Details

- **CPU Frequency:** Dynamic (160MHz for logic, 20MHz for idle).
- **Graphics:** Custom `MochiFace` library with double buffering concepts (via SSD1306 internal buffer).
- **Communication:** USB-CDC enabled for serial monitoring and debugging on boot.

---

## 🤖 Future Roadmap
- [ ] BLE integration for remote control.
- [ ] Sound effects using a small piezo buzzer.
- [ ] More complex "personality" states based on long-term interaction.

---

## 🖋️ License
This project is licensed under the MIT License - feel free to build your own Mochi family!

---
*Created with ❤️ by [Your Name/GitHub Handle]*

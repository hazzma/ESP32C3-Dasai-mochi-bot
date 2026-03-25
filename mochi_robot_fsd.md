# FSD: Robot Mochi C3 v1.0

## 1. Project Overview
Robot Mochi C3 adalah robot mini berbasis ESP32-C3 yang berfokus pada ekspresi wajah (OLED) dan efisiensi daya. Firmware dirancang secara modular, non-blocking, dan dioptimalkan untuk penggunaan baterai jangka panjang.

## 2. Hardware Specification
- **Core:** ESP32-C3 Super Mini
- **Display:** OLED SSD1306 128x64 (I2C)
- **Sensor:** MPU6050 (IMU) & Touch Sensor TTP223
- **Power:** LiPo 400mAh with ME4054B Charger
- **Clock Speed:** Underclocked to 20MHz (Low Power Mode)

### 2.1 Pinout Configuration
| Connection | Pin Number | Function |
| :--- | :--- | :--- |
| **Touch Sensor** | GPIO 10 | Input (Pull-up/Interrupt) |
| **OLED SDA** | GPIO 9 | I2C Data |
| **OLED SCK** | GPIO 8 | I2C Clock |
| **PIN_CHRG** | GPIO 1 | Charging Status (Low = Charging) |
| **PIN_BAT_ADC** | GPIO 0 | Battery Level (Voltage Divider 220k/220k) |
| **MPU6050 INT** | GPIO 3 | Motion Interrupt |

## 3. Software Architecture (Modular)

### 3.1 Main Controller ([main.cpp](file:///c:/Users/hanse/OneDrive/Documents/PlatformIO/Projects/Mpchi%20Face%20C3/src/main.cpp))
- Inisialisasi Core (Set CPU frequency to 20MHz).
- Loop utama non-blocking (fokus pada penanganan state machine).
- Manajemen komunikasi antar modul.

### 3.2 Face Engine (`face.h/cpp`)
- Mengelola render bitmap/emoji di OLED.
- Menampilkan indikator baterai di pojok kanan atas.
- **Icon Charging:** Muncul otomatis di sebelah persentase saat `PIN_CHRG` aktif.
- List Emoji: Happy, Sad, Blink, Neutral, etc.

### 3.3 Battery Manager (`battery.h/cpp`)
- **ADC Reading:** Membaca tegangan baterai dari GPIO 0.
- **Smoothing Logic:** Menggunakan moving average atau lerp agar persentase tidak "lompat" saat kabel charger dicolok/dicabut.
- **Auto-Scale:** Menyesuaikan level tegangan 3.0V - 4.2V ke 0% - 100%.

### 3.4 IMU Module (`mpu_handler.h/cpp`)
- Integrasi MPU6050.
- **Toggle Feature:** Global `#define USE_IMU` untuk mematikan/menghidupkan (save power).
- Handled via Interrupt (GPIO 3) untuk menghindari polling yang membebani CPU.

## 4. Power Management
- **CPU Clock:** 20MHz (Standard Operating Mode).
- **Future Update:** Fitur scaling ke 160MHz saat Bluetooth (BT) diaktifkan.
- **Efficiency Rule:** Dilarang menggunakan `delay()`. Gunakan `millis()` based scheduling atau ISR.

## 5. Charging Characterization (ME4054B)
- **Resistor PROG:** 5.1k Ohms.
- **Charging Current:** ~200mA (0.5C untuk baterai 400mAh).
- **Logic:** Deteksi transisi pada `PIN_CHRG` dan update flag charging ke Face Engine.

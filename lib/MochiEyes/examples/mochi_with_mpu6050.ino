/*
  MochiEyes — Contoh dengan MPU-6050
  Hardware: ESP32 + OLED SSD1306 0.96" + MPU-6050
  
  Wiring:
    OLED SDA  → GPIO 21
    OLED SCL  → GPIO 22
    MPU SDA   → GPIO 21  (same I2C bus)
    MPU SCL   → GPIO 22
    OLED VCC  → 3.3V
    MPU VCC   → 3.3V
*/

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "MochiEyes.h"

MochiEyes mochi;
Adafruit_MPU6050 mpu;

// ── Threshold sensor ────────────────────────────────────
#define SHAKE_THRESHOLD   15.0f   // m/s² — guncangan
#define TILT_SCALE        0.7f    // sensitivity pupil ke tilt

uint32_t lastInteraction = 0;
uint32_t lastShakeCheck  = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  // ── Init OLED ─────────────────────────────────────────
  if (!mochi.begin()) {
    Serial.println("OLED gagal!");
    while (1);
  }
  mochi.setExpression(EXPR_HAPPY);
  mochi.setAutoBlink(true, 2000, 5000);
  mochi.setAutoIdle(false);     // matiin idle, kita kasih data dari gyro

  // ── Init MPU-6050 ─────────────────────────────────────
  if (!mpu.begin()) {
    Serial.println("MPU-6050 gagal! cek wiring.");
    while (1);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("Mochi siap!");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // ── Deteksi shake ─────────────────────────────────────
  float totalAcc = sqrt(
    a.acceleration.x * a.acceleration.x +
    a.acceleration.y * a.acceleration.y +
    a.acceleration.z * a.acceleration.z
  );
  // totalAcc ~9.8 saat diam, lebih besar saat digoyang
  float shakeMag = abs(totalAcc - 9.81f);

  if (shakeMag > SHAKE_THRESHOLD && millis() - lastShakeCheck > 500) {
    lastShakeCheck = millis();
    mochi.onShake();      // → DIZZY 3 detik
    lastInteraction = millis();
  }

  // ── Pupil dari tilt ───────────────────────────────────
  // a.acceleration.x: miring kiri/kanan
  // a.acceleration.y: miring depan/belakang
  float pupilX = constrain(-a.acceleration.x * TILT_SCALE, -12.0f, 12.0f);
  float pupilY = constrain( a.acceleration.y * TILT_SCALE, -5.0f,  5.0f);
  mochi.setPupilOffset(pupilX, pupilY);

  // ── Idle timer → ekspresi otomatis ────────────────────
  // (di sini "idle" artinya ga ada shake/pat, bukan ga ada gerak)
  // kalo lo punya touch sensor, update lastInteraction di situ juga
  uint32_t idleMs = millis() - lastInteraction;
  mochi.onIdle(idleMs);

  // ── Update display ────────────────────────────────────
  mochi.update();

  delay(30);   // ~33 FPS
}

/*
  ── Cara pakai fungsi lain ─────────────────────────────

  // Ganti ekspresi manual:
  mochi.setExpression(EXPR_ANGRY);

  // Trigger blink sekali:
  mochi.blink();

  // Mode auto (ekspresi ganti sendiri):
  mochi.setAutoMode(true, 5000);  // ganti tiap 5 detik

  // Dari touch sensor:
  if (touchDetected) mochi.onPat();  // → LOVE 3 detik

  // Tanpa gyro (pupil idle random):
  mochi.setAutoIdle(true);
  mochi.setPupilOffset(0, 0);  // ga usah di-set tiap loop
*/

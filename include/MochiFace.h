#ifndef MOCHI_FACE_H
#define MOCHI_FACE_H

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_SDA 9
#define OLED_SCK 8

enum FaceType {
    FACE_NEUTRAL,
    FACE_HAPPY,
    FACE_SAD,
    FACE_BLINK,
    FACE_WINK,          // Satu mata kedip
    FACE_CHARGING,      // Animasi rotating saat charging
    FACE_DIZZY,         // Mata spiral abis dikocok
    FACE_ANGRY,         // Marah, > < eyes
    FACE_LOVE,          // Heart eyes
    FACE_SURPRISE,      // Mata bulat kaget (pat pat)
    FACE_TIRED,         // Mata setengah tutup ngantuk
    FACE_CURIOUS,       // Mata miring curious (setelah idle)
    FACE_CONFUSED,      // Mata gelisah shaking (sebelum marah)
    FACE_FLIRTY,        // Wink + blush (setelah di-elus lama)
};

class MochiFace {
public:
    MochiFace();
    void begin();
    void update(FaceType type, int batteryPct, bool isCharging, int offsetX = 0, int offsetY = 0, bool leftWink = false);

private:
    Adafruit_SSD1306 _display;

    void drawBattery(int pct, bool charging);
    void drawFace(FaceType type, int offsetX, int offsetY, bool leftWink);
    void drawEye(int x, int y, int w, int h, int radius, bool open, bool wink);
    void drawHeart(int cx, int cy, int size);

    // Geometry for eyes
    const int eyeW = 18;
    const int eyeH = 18;
    const int eyeSpace = 38;
    const int eyeY = 32;
};

#endif

#include "MochiFace.h"

MochiFace::MochiFace() : _display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET) {}

void MochiFace::begin() {
    Wire.begin(OLED_SDA, OLED_SCK);
    Wire.setClock(400000);
    if(!_display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {}
    _display.clearDisplay();
    _display.display();
}

void MochiFace::update(FaceType type, int batteryPct, bool isCharging, int offsetX, int offsetY, bool leftWink) {
    _display.clearDisplay();
    drawBattery(batteryPct, isCharging);
    drawFace(type, offsetX, offsetY, leftWink);
    _display.display();
}

void MochiFace::drawBattery(int pct, bool charging) {
    int x = SCREEN_WIDTH - 25;
    int y = 2;
    int w = 20;
    int h = 10;

    _display.drawRect(x, y, w, h, SSD1306_WHITE);
    _display.drawRect(x + w, y + 2, 2, 6, SSD1306_WHITE);

    int fillW = (pct * (w - 4)) / 100;
    _display.fillRect(x + 2, y + 2, fillW, h - 4, SSD1306_WHITE);

    if (charging) {
        // Lightning bolt
        int bx = x - 10;
        int by = y;
        _display.drawLine(bx + 5, by, bx + 2, by + 5, SSD1306_WHITE);
        _display.drawLine(bx + 2, by + 5, bx + 6, by + 5, SSD1306_WHITE);
        _display.drawLine(bx + 6, by + 5, bx + 3, by + 10, SSD1306_WHITE);
    }
}

// Helper: draw a single eye (rect with rounded corners, or half-moon if wink)
void MochiFace::drawEye(int x, int y, int w, int h, int radius, bool open, bool wink) {
    if (wink) {
        // Drawn as a horizontal line (shut eye)
        _display.drawFastHLine(x, y + h / 2, w, SSD1306_WHITE);
        _display.drawFastHLine(x, y + h / 2 + 1, w, SSD1306_WHITE);
    } else if (open) {
        _display.fillRoundRect(x, y, w, h, radius, SSD1306_WHITE);
    } else {
        // Tired: draws just the bottom half open
        _display.fillRoundRect(x, y + h/2, w, h/2, radius, SSD1306_WHITE);
    }
}

void MochiFace::drawHeart(int cx, int cy, int size) {
    _display.fillCircle(cx - size/2, cy - size/4, size/2, SSD1306_WHITE);
    _display.fillCircle(cx + size/2, cy - size/4, size/2, SSD1306_WHITE);
    _display.fillTriangle(cx - size, cy, cx + size, cy, cx, cy + size, SSD1306_WHITE);
}

void MochiFace::drawFace(FaceType type, int offsetX, int offsetY, bool leftWink) {
    unsigned long t = millis();

    int centerX = (SCREEN_WIDTH / 2) + offsetX;
    int leftEyeX  = centerX - (eyeSpace / 2) - (eyeW / 2);
    int rightEyeX = centerX + (eyeSpace / 2) - (eyeW / 2);

    // Subtle breathe animation
    int breatheY = (int)(sin(t / 600.0) * 1.5);
    int eyeTopY = (eyeY - (eyeH / 2)) + breatheY + offsetY;

    // Constrain eyes inside screen
    leftEyeX  = constrain(leftEyeX,  2, SCREEN_WIDTH - eyeW - 2);
    rightEyeX = constrain(rightEyeX, 2, SCREEN_WIDTH - eyeW - 2);
    eyeTopY   = constrain(eyeTopY,   2, SCREEN_HEIGHT - eyeH - 10);

    int ecx_L = leftEyeX  + eyeW / 2;
    int ecx_R = rightEyeX + eyeW / 2;
    int ecy   = eyeTopY + eyeH / 2;

    int mouthY = eyeTopY + eyeH + 8; // Mouth reference line

    switch(type) {
        // ── NEUTRAL ──────────────────────────────────────────────────
        case FACE_NEUTRAL:
        default:
            drawEye(leftEyeX,  eyeTopY, eyeW, eyeH, 3, true, leftWink);
            drawEye(rightEyeX, eyeTopY, eyeW, eyeH, 3, true, false);
            break;

        // ── HAPPY ────────────────────────────────────────────────────
        case FACE_HAPPY: {
            // Half-moon upward arc eyes
            int r = eyeW / 2 + 2;
            _display.fillCircle(ecx_L, ecy, r, SSD1306_WHITE);
            _display.fillCircle(ecx_R, ecy, r, SSD1306_WHITE);
            // Crop bottom half
            _display.fillRect(leftEyeX  - 1, ecy + 1, eyeW + 2, r + 4, SSD1306_BLACK);
            _display.fillRect(rightEyeX - 1, ecy + 1, eyeW + 2, r + 4, SSD1306_BLACK);
            // Smile
            _display.drawLine(centerX - 14, mouthY, centerX, mouthY + 8, SSD1306_WHITE);
            _display.drawLine(centerX, mouthY + 8, centerX + 14, mouthY, SSD1306_WHITE);
            break;
        }

        // ── PETTING / BLISSFUL ─────────────────────────────────────
        case FACE_FLIRTY: {
            // Left: wink. Right: normal. Plus blush dots
            _display.drawFastHLine(leftEyeX, eyeTopY + eyeH / 2, eyeW, SSD1306_WHITE);
            _display.drawFastHLine(leftEyeX, eyeTopY + eyeH / 2 + 1, eyeW, SSD1306_WHITE);
            drawEye(rightEyeX, eyeTopY, eyeW, eyeH, 3, true, false);
            // Blush marks
            _display.fillRect(leftEyeX - 8, ecy + 6, 6, 3, SSD1306_WHITE);
            _display.fillRect(rightEyeX + eyeW + 2, ecy + 6, 6, 3, SSD1306_WHITE);
            // Small smile
            _display.drawLine(centerX - 8, mouthY + 2, centerX + 8, mouthY + 2, SSD1306_WHITE);
            break;
        }

        // ── SAD ──────────────────────────────────────────────────────
        case FACE_SAD:
            _display.fillRoundRect(leftEyeX,  eyeTopY + 4, eyeW, eyeH - 6, 2, SSD1306_WHITE);
            _display.fillRoundRect(rightEyeX, eyeTopY + 4, eyeW, eyeH - 6, 2, SSD1306_WHITE);
            // Frowning mouth
            _display.drawLine(centerX - 12, mouthY + 6, centerX, mouthY, SSD1306_WHITE);
            _display.drawLine(centerX, mouthY, centerX + 12, mouthY + 6, SSD1306_WHITE);
            break;

        // ── BLINK ────────────────────────────────────────────────────
        case FACE_BLINK:
            _display.fillRect(leftEyeX,  eyeTopY + eyeH/2, eyeW, 3, SSD1306_WHITE);
            _display.fillRect(rightEyeX, eyeTopY + eyeH/2, eyeW, 3, SSD1306_WHITE);
            break;

        // ── WINK ─────────────────────────────────────────────────────
        case FACE_WINK:
            // Left eye winks
            _display.drawFastHLine(leftEyeX, eyeTopY + eyeH / 2, eyeW, SSD1306_WHITE);
            _display.drawFastHLine(leftEyeX, eyeTopY + eyeH / 2 + 1, eyeW, SSD1306_WHITE);
            drawEye(rightEyeX, eyeTopY, eyeW, eyeH, 3, true, false);
            break;

        // ── TIRED ────────────────────────────────────────────────────
        case FACE_TIRED: {
            // Top half of eyes blacked out (half-closed)
            drawEye(leftEyeX,  eyeTopY, eyeW, eyeH, 3, true, false);
            drawEye(rightEyeX, eyeTopY, eyeW, eyeH, 3, true, false);
            // Black upper half of eye
            _display.fillRect(leftEyeX  - 1, eyeTopY - 1, eyeW + 2, eyeH / 2, SSD1306_BLACK);
            _display.fillRect(rightEyeX - 1, eyeTopY - 1, eyeW + 2, eyeH / 2, SSD1306_BLACK);
            break;
        }

        // ── CURIOUS ──────────────────────────────────────────────────
        case FACE_CURIOUS: {
            // One eye slightly bigger/taller - head-tilt curiosity
            _display.fillRoundRect(leftEyeX,  eyeTopY - 3, eyeW, eyeH + 5, 3, SSD1306_WHITE);
            _display.fillRoundRect(rightEyeX, eyeTopY + 2, eyeW, eyeH - 2, 3, SSD1306_WHITE);
            // Small "?" mark in corner
            _display.setCursor(rightEyeX + eyeW + 3, eyeTopY);
            _display.setTextSize(1);
            _display.setTextColor(SSD1306_WHITE);
            _display.print("?");
            break;
        }

        // ── SURPRISE (PAT PAT) ────────────────────────────────────────
        case FACE_SURPRISE: {
            int r = eyeW / 2 + 3;
            _display.fillCircle(ecx_L, ecy, r, SSD1306_WHITE);
            _display.fillCircle(ecx_R, ecy, r, SSD1306_WHITE);
            // Pupils (small dot inside)
            _display.fillCircle(ecx_L, ecy, 3, SSD1306_BLACK);
            _display.fillCircle(ecx_R, ecy, 3, SSD1306_BLACK);
            // "!" mark
            _display.setCursor(centerX - 3, mouthY + 2);
            _display.setTextSize(1);
            _display.setTextColor(SSD1306_WHITE);
            _display.print("!");
            break;
        }

        // ── CONFUSED (PRE-ANGRY) ──────────────────────────────────────
        case FACE_CONFUSED: {
            // Eyes shaking horizontally (RoboEyes anim_confused style)
            int shake = (int)(sin(t / 50.0) * 5);
            _display.fillRoundRect(leftEyeX  + shake, eyeTopY, eyeW, eyeH, 3, SSD1306_WHITE);
            _display.fillRoundRect(rightEyeX + shake, eyeTopY, eyeW, eyeH, 3, SSD1306_WHITE);
            // Sweat drop
            _display.fillCircle(rightEyeX + eyeW + 5, eyeTopY - 4, 3, SSD1306_WHITE);
            _display.drawFastVLine(rightEyeX + eyeW + 5, eyeTopY - 8, 5, SSD1306_WHITE);
            break;
        }

        // ── CHARGING ─────────────────────────────────────────────────
        case FACE_CHARGING: {
            float rad = (t / 5 % 360) * 3.14159f / 180.0f;
            int orbit = 7;
            int pupilR = 5;
            // Orbiting dot
            _display.fillCircle(ecx_L, ecy, eyeW/2 + 1, SSD1306_WHITE);
            _display.fillCircle(ecx_R, ecy, eyeW/2 + 1, SSD1306_WHITE);
            // Pupils following orbit
            _display.fillCircle(ecx_L + (int)(cos(rad) * orbit), ecy + (int)(sin(rad) * orbit), pupilR, SSD1306_BLACK);
            _display.fillCircle(ecx_R + (int)(cos(rad + 3.14f) * orbit), ecy + (int)(sin(rad + 3.14f) * orbit), pupilR, SSD1306_BLACK);
            break;
        }

        // ── DIZZY ─────────────────────────────────────────────────────
        case FACE_DIZZY: {
            float rad = (t / 3 % 360) * 3.14159f / 180.0f;
            for (int i = 0; i < 3; i++) {
                int r = 4 + i * 3;
                float a = rad + i * 2.0;
                _display.drawCircle(ecx_L, ecy, r, SSD1306_WHITE);
                _display.drawCircle(ecx_R, ecy, r, SSD1306_WHITE);
                _display.fillCircle(ecx_L + (int)(cos(a)*r), ecy + (int)(sin(a)*r), 2, SSD1306_WHITE);
                _display.fillCircle(ecx_R + (int)(cos(a)*r), ecy + (int)(sin(a)*r), 2, SSD1306_WHITE);
            }
            // Stars around head
            for (int s = 0; s < 4; s++) {
                float sa = (t / 8 % 360 + s * 90) * 3.14159f / 180.0f;
                int sx = SCREEN_WIDTH/2 + (int)(cos(sa) * 28);
                int sy = 20 + (int)(sin(sa) * 14);
                _display.fillCircle(sx, sy, 2, SSD1306_WHITE);
            }
            break;
        }

        // ── ANGRY ────────────────────────────────────────────────────
        case FACE_ANGRY: {
            int es = 10;
            // > < eye shapes
            _display.drawLine(leftEyeX,      eyeTopY,       leftEyeX + es, eyeTopY + es, SSD1306_WHITE);
            _display.drawLine(leftEyeX,      eyeTopY + es*2, leftEyeX + es, eyeTopY + es, SSD1306_WHITE);
            _display.drawLine(rightEyeX + es, eyeTopY,       rightEyeX,     eyeTopY + es, SSD1306_WHITE);
            _display.drawLine(rightEyeX + es, eyeTopY + es*2, rightEyeX,    eyeTopY + es, SSD1306_WHITE);
            // Angry flat mouth
            _display.drawFastHLine(centerX - 12, mouthY, 24, SSD1306_WHITE);
            _display.drawFastHLine(centerX - 12, mouthY + 1, 24, SSD1306_WHITE);
            // Anger mark
            int mx = rightEyeX + eyeW + 3;
            int my = eyeTopY - 3;
            _display.drawLine(mx, my,   mx+5, my+5, SSD1306_WHITE);
            _display.drawLine(mx+5, my, mx,   my+5, SSD1306_WHITE);
            _display.drawPixel(mx + 2, my - 2, SSD1306_WHITE);
            break;
        }

        // ── LOVE ─────────────────────────────────────────────────────
        case FACE_LOVE: {
            // Pulsing heart eyes
            int pulse = (int)(sin(t / 200.0) * 2);
            drawHeart(ecx_L, ecy - 2, 10 + pulse);
            drawHeart(ecx_R, ecy - 2, 10 + pulse);
            // Small heart floating up occasionally
            if ((t / 500) % 3 == 0) {
                int fy = (int)(eyeTopY - ((t / 20) % 20));
                drawHeart(ecx_R + 18, fy + 10, 5);
            }
            // Smile
            _display.drawLine(centerX - 12, mouthY, centerX, mouthY + 8, SSD1306_WHITE);
            _display.drawLine(centerX, mouthY + 8, centerX + 12, mouthY, SSD1306_WHITE);
            break;
        }
    }
}

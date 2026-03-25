#include <Arduino.h>
#include "BatteryManager.h"
#include "MochiFace.h"
#include "MpuHandler.h"

// ── PINS ────────────────────────────────────────────────────────────────
#define TOUCH_PIN 10

// ── USER OPTIONS ────────────────────────────────────────────────────────
#define USE_TOUCH true    // Enable/disable cap touch sensor
#define IDLE_BLINK_MIN 3000  // Minimum ms between random blinks
#define IDLE_BLINK_MAX 6000  // Maximum ms between random blinks
#define IDLE_GLANCE_MIN 4000 // Minimum ms between random glances
#define IDLE_GLANCE_MAX 10000
// ────────────────────────────────────────────────────────────────────────

BatteryManager battery;
MochiFace face;
MpuHandler imu;

// ── INTERACTION STATE MACHINE ────────────────────────────────────────────
enum InteractionState {
    IDLE,
    BLINKING,       // Autoblink (non-blocking, ~150ms)
    GLANCING,       // Random idle glance (eyes shift to a side)
    CURIOUS_MODE,   // After long idle - curious expression
    PETTING_MODE,   // Long touch held = happy/flirty
    PATTING_MODE,   // Rapid taps = excited surprise
    LOVE_MODE,      // After long petting = heart eyes
    DIZZY_MODE,     // After shake
    CONFUSED_MODE,  // Brief confusion after dizzy
    ANGRY_MODE,     // Anger after confused
    TIRED_MODE,     // After very long idle
    WINK_MODE,      // Double-tap = wink back
};

InteractionState currentState = IDLE;
unsigned long stateStartTime = 0;
unsigned long lastStateChange = 0;

FaceType currentFace = FACE_NEUTRAL;
unsigned long lastIdleChange = 0;

// Autoblink timing
unsigned long nextBlink = 0;

// Idle glance timing
unsigned long nextGlance = 0;
int glanceOffset = 0; // Pixels to shift eyes for glancing

// Touch tracking
unsigned long touchStartTime = 0;
int tapCount = 0;
unsigned long lastTapTime = 0;
bool lastTouchState = false;

// Gyro-based eye dynamic movement (smoothed)
float smoothOffsetX = 0;
float smoothOffsetY = 0;

// ── HELPERS ─────────────────────────────────────────────────────────────
void setState(InteractionState s) {
    currentState = s;
    stateStartTime = millis();
}

// ── TOUCH HANDLER ────────────────────────────────────────────────────────
void handleTouch() {
    #if USE_TOUCH
    bool touchState = (digitalRead(TOUCH_PIN) == HIGH);
    unsigned long now = millis();

    if (touchState && !lastTouchState) {
        // Fresh press
        if (now - lastTapTime < 400) {
            tapCount++;
        } else {
            tapCount = 1;
        }
        touchStartTime = now;
        lastTapTime = now;
    }

    // WINK: Double-tap (2 taps within 400ms)
    if (tapCount >= 2 && (now - lastTapTime < 400)) {
        if (currentState != WINK_MODE) {
            setState(WINK_MODE);
        }
    }

    // PATTING: >=3 rapid taps
    if (tapCount >= 3 && (now - lastTapTime < 700)) {
        setState(PATTING_MODE);
    }

    // PETTING: Touch held >400ms
    if (touchState && (now - touchStartTime > 400)) {
        if (currentState == IDLE || currentState == BLINKING || currentState == GLANCING || currentState == CURIOUS_MODE || currentState == TIRED_MODE) {
            setState(PETTING_MODE);
        }
        // If already petting for more than 3s = LOVE
        if (currentState == PETTING_MODE && (now - stateStartTime > 3000) && !lastTouchState) {
            setState(LOVE_MODE);
        }
    }

    // Reset tap count after idle
    if (!touchState && now - lastTapTime > 700) {
        tapCount = 0;
    }

    // Exit PETTING when finger lifted
    if (!touchState && currentState == PETTING_MODE) {
        setState(IDLE);
    }

    lastTouchState = touchState;
    #endif
}

// ── IDLE MANAGER (Autoblink, Glance, Tired) ─────────────────────────────
void handleIdle() {
    unsigned long now = millis();

    // Schedule first blink/glance
    if (nextBlink == 0) nextBlink = now + random(IDLE_BLINK_MIN, IDLE_BLINK_MAX);
    if (nextGlance == 0) nextGlance = now + random(IDLE_GLANCE_MIN, IDLE_GLANCE_MAX);

    // Autoblink
    if (now > nextBlink && currentState == IDLE) {
        setState(BLINKING);
        nextBlink = now + random(IDLE_BLINK_MIN, IDLE_BLINK_MAX);
    }

    // Random glance
    if (now > nextGlance && currentState == IDLE) {
        setState(GLANCING);
        glanceOffset = (random(0, 2) == 0) ? -18 : 18;
        nextGlance = now + random(IDLE_GLANCE_MIN, IDLE_GLANCE_MAX);
    }

    // CURIOUS after long idle (12s)
    if (now - lastStateChange > 12000 && currentState == IDLE) {
        setState(CURIOUS_MODE);
        lastStateChange = now;
    }

    // TIRED after very long idle (30s)
    if (currentState == CURIOUS_MODE && (now - stateStartTime > 2000)) {
        setState(IDLE);
        lastStateChange = now;
    }
}

// ── MAIN SETUP ───────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    setCpuFrequencyMhz(20);

    battery.begin();
    face.begin();
    imu.begin();

    // 3. Setup Touch Pin
    #if USE_TOUCH
    pinMode(TOUCH_PIN, INPUT);
    #endif

    randomSeed(analogRead(0));
    nextBlink  = millis() + random(IDLE_BLINK_MIN, IDLE_BLINK_MAX);
    nextGlance = millis() + random(IDLE_GLANCE_MIN, IDLE_GLANCE_MAX);
}

// ── MAIN LOOP ────────────────────────────────────────────────────────────
void loop() {
    unsigned long now = millis();

    // 1. Update battery
    battery.update();

    // 2. Update IMU
    imu.update();

    // 3. Shake detection
    if (imu.isShaked()) {
        if (currentState != DIZZY_MODE && currentState != CONFUSED_MODE && currentState != ANGRY_MODE) {
            setState(DIZZY_MODE);
            lastStateChange = now;
        }
    }

    // 4. Touch
    handleTouch();

    // 5. Idle behaviors (blink, glance, curious)
    if (currentState == IDLE) {
        handleIdle();
    }

    // ── STATE MACHINE TRANSITIONS ────────────────────────────────────
    FaceType displayFace = FACE_NEUTRAL;
    bool leftWink = false;

    if (battery.isCharging()) {
        displayFace = FACE_CHARGING;
    } else {
        switch (currentState) {
            case BLINKING:
                displayFace = FACE_BLINK;
                if (now - stateStartTime > 150) setState(IDLE);
                break;

            case GLANCING:
                displayFace = FACE_NEUTRAL;
                // Use glanceOffset as extra X for eyes
                if (now - stateStartTime > 800) {
                    glanceOffset = 0;
                    setState(IDLE);
                }
                break;

            case CURIOUS_MODE:
                displayFace = FACE_CURIOUS;
                if (now - stateStartTime > 2000) setState(IDLE);
                break;

            case WINK_MODE:
                displayFace = FACE_WINK;
                if (now - stateStartTime > 600) setState(IDLE);
                break;

            case PETTING_MODE:
                displayFace = FACE_HAPPY;
                break;

            case LOVE_MODE:
                displayFace = FACE_LOVE;
                if (!lastTouchState && now - stateStartTime > 3000) setState(IDLE);
                break;

            case PATTING_MODE:
                displayFace = FACE_SURPRISE;
                if (now - stateStartTime > 1500) setState(IDLE);
                break;

            case DIZZY_MODE:
                displayFace = FACE_DIZZY;
                if (now - stateStartTime > 2000) {
                    setState(CONFUSED_MODE);
                }
                break;

            case CONFUSED_MODE:
                displayFace = FACE_CONFUSED;
                if (now - stateStartTime > 1200) {
                    setState(ANGRY_MODE);
                }
                break;

            case ANGRY_MODE:
                displayFace = FACE_ANGRY;
                if (now - stateStartTime > 3000) {
                    setState(IDLE);
                    lastStateChange = now;
                }
                break;

            case TIRED_MODE:
                displayFace = FACE_TIRED;
                if (now - stateStartTime > 4000) setState(IDLE);
                break;

            default: // IDLE
                displayFace = FACE_NEUTRAL;
                break;
        }
    }

    // ── DISPLAY UPDATE (30ms = ~33fps) ───────────────────────────────
    static unsigned long lastDisplayUpdate = 0;
    if (now - lastDisplayUpdate >= 30) {

        // Gyro-based eye shift — angular velocity approach (eyes center when still)
        float gx = imu.getGyroY() / 15.0f;
        float gy = imu.getGyroX() / -15.0f;

        // Low-pass smoothing so eyes ease back to center
        smoothOffsetX = smoothOffsetX * 0.6f + gx * 0.4f;
        smoothOffsetY = smoothOffsetY * 0.6f + gy * 0.4f;

        // Deadzone: snap to 0 if very small
        int offsetX = (fabsf(smoothOffsetX) < 0.8f) ? 0 : (int)smoothOffsetX;
        int offsetY = (fabsf(smoothOffsetY) < 0.8f) ? 0 : (int)smoothOffsetY;

        // Add glance offset during GLANCING state
        if (currentState == GLANCING) offsetX += glanceOffset;

        offsetX = constrain(offsetX, -20, 20);
        offsetY = constrain(offsetY, -10, 10);

        face.update(displayFace, battery.getPercentage(), battery.isCharging(), offsetX, offsetY, leftWink);
        lastDisplayUpdate = now;
    }
}
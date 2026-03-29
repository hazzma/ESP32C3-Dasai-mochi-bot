#include <Arduino.h>
#include "BatteryManager.h"
#include "MochiFace.h"
#include "MochiEyes.h"
#include "MpuHandler.h"

// ── PINS ────────────────────────────────────────────────────────────────
#define TOUCH_PIN 10
#define MOCHI_SDA 9
#define MOCHI_SCL 8

// ── USER OPTIONS ────────────────────────────────────────────────────────
#define USE_TOUCH true    // Enable/disable cap touch sensor
// ────────────────────────────────────────────────────────────────────────

BatteryManager battery;
MochiFace face;             // Our library (for unique expressions)
MochiEyes eyes(MOCHI_SDA, MOCHI_SCL); // Claude's library (primary)
MpuHandler imu;

// ── INTERACTION STATE MACHINE ────────────────────────────────────────────
enum InteractionState {
    IDLE,
    PETTING_MODE,   
    PATTING_MODE,   
    LOVE_MODE,      
    DIZZY_MODE,     
    CONFUSED_MODE,  
    ANGRY_MODE,     
    WINK_MODE,      
};

InteractionState currentState = IDLE;
unsigned long stateStartTime = 0;

// Touch tracking
unsigned long touchStartTime = 0;
int tapCount = 0;
unsigned long lastTapTime = 0;
bool lastTouchState = false;

// ── HELPERS ─────────────────────────────────────────────────────────────
void setState(InteractionState s) {
    currentState = s;
    stateStartTime = millis();

    // Sync MochiEyes if it's a standard expression
    switch (s) {
        case IDLE:         eyes.setExpression(EXPR_NORMAL); break;
        case PETTING_MODE: eyes.setExpression(EXPR_HAPPY); break;
        case PATTING_MODE: eyes.setExpression(EXPR_SURPRISED); break;
        case LOVE_MODE:    eyes.setExpression(EXPR_LOVE); break;
        case DIZZY_MODE:   eyes.setExpression(EXPR_DIZZY); break;
        case ANGRY_MODE:   eyes.setExpression(EXPR_ANGRY); break;
        default: break;
    }
}

// ── TOUCH HANDLER ────────────────────────────────────────────────────────
void handleTouch() {
    #if USE_TOUCH
    bool touchState = (digitalRead(TOUCH_PIN) == HIGH);
    unsigned long now = millis();

    if (touchState && !lastTouchState) {
        if (now - lastTapTime < 400) tapCount++;
        else tapCount = 1;
        touchStartTime = now;
        lastTapTime = now;
    }

    if (tapCount >= 2 && (now - lastTapTime < 400)) {
        if (currentState != WINK_MODE) setState(WINK_MODE);
    }

    if (tapCount >= 3 && (now - lastTapTime < 700)) {
        setState(PATTING_MODE);
    }

    if (touchState && (now - touchStartTime > 400)) {
        if (currentState == IDLE) setState(PETTING_MODE);
        if (currentState == PETTING_MODE && (now - stateStartTime > 3000)) {
            setState(LOVE_MODE);
        }
    }

    if (!touchState && now - lastTapTime > 700) tapCount = 0;
    if (!touchState && currentState == PETTING_MODE) setState(IDLE);

    lastTouchState = touchState;
    #endif
}

// ── MAIN SETUP ───────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    setCpuFrequencyMhz(20);

    battery.begin();
    imu.begin();
    
    // Init both libraries
    face.begin();
    eyes.begin();
    
    eyes.setAutoBlink(true);
    eyes.setAutoIdle(false); 
    
    #if USE_TOUCH
    pinMode(TOUCH_PIN, INPUT);
    #endif

    randomSeed(analogRead(0));
    setState(IDLE);
}

// ── MAIN LOOP ────────────────────────────────────────────────────────────
void loop() {
    unsigned long now = millis();

    battery.update();
    imu.update();

    if (imu.isShaked() && currentState != DIZZY_MODE && currentState != CONFUSED_MODE && currentState != ANGRY_MODE) {
        setState(DIZZY_MODE);
    }

    handleTouch();

    float gx = imu.getGyroY() / 15.0f;
    float gy = imu.getGyroX() / -15.0f;
    eyes.setPupilOffset(gx, gy);

    bool useOurLib = false;
    FaceType ourFace = FACE_NEUTRAL;

    if (battery.isCharging()) {
        useOurLib = true;
        ourFace = FACE_CHARGING;
    } else {
        switch (currentState) {
            case WINK_MODE:
                useOurLib = true;
                ourFace = FACE_WINK;
                if (now - stateStartTime > 800) setState(IDLE);
                break;
            case CONFUSED_MODE:
                useOurLib = true;
                ourFace = FACE_CONFUSED;
                if (now - stateStartTime > 1200) setState(ANGRY_MODE);
                break;
            case IDLE:
                if (now - stateStartTime > 20000) eyes.setExpression(EXPR_SLEEPY);
                break;
            case DIZZY_MODE:
                if (now - stateStartTime > 2000) setState(CONFUSED_MODE);
                break;
            case LOVE_MODE:
                if (!lastTouchState && now - stateStartTime > 3000) setState(IDLE);
                break;
            case ANGRY_MODE:
                if (now - stateStartTime > 3000) setState(IDLE);
                break;
            case PATTING_MODE:
                if (now - stateStartTime > 1500) setState(IDLE);
                break;
            default:
                break;
        }
    }

    static unsigned long lastDisplayUpdate = 0;
    if (now - lastDisplayUpdate >= 30) {
        if (useOurLib) {
            face.update(ourFace, battery.getPercentage(), battery.isCharging(), (int)gx, (int)gy);
        } else {
            eyes.update(); 
        }
        lastDisplayUpdate = now;
    }
}
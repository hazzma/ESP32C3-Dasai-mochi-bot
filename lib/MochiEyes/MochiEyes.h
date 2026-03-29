#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W 128
#define SCREEN_H 64

// ── Ekspresi ──────────────────────────────────────────────
enum MochiExpression {
  EXPR_HAPPY,
  EXPR_NORMAL,
  EXPR_CURIOUS,
  EXPR_BORED,
  EXPR_ANGRY,
  EXPR_DIZZY,
  EXPR_LOVE,
  EXPR_SLEEPY,
  EXPR_SURPRISED,
  EXPR_EXCITED,
  EXPR_SAD,
};

// ── Config tiap ekspresi ──────────────────────────────────
struct ExprConfig {
  uint8_t openH;       // tinggi mata (px)
  bool    arch;        // lengkung atas (happy arch)
  bool    half;        // setengah tutup (bored/sleepy)
  bool    smile;       // gambar senyum
  bool    frown;       // gambar cemberut
  bool    angryBrow;   // alis marah
  bool    sadBrow;     // alis sedih
  bool    dizzyAnim;   // spiral dizzy
  bool    heartPupil;  // pupil hati
  bool    starPupil;   // pupil bintang
  bool    ovalEye;     // mata bulat (surprised)
  bool    zzAnim;      // zzz sleep
  uint8_t pupilR;      // radius pupil
};

class MochiEyes {
public:
  // ── Constructor ──────────────────────────────────────────
  MochiEyes(uint8_t sda = SDA, uint8_t scl = SCL,
             uint8_t addr = 0x3C, uint8_t rst = -1);

  bool  begin();
  void  update();   // panggil di loop() setiap saat

  // ── Set ekspresi ─────────────────────────────────────────
  void  setExpression(MochiExpression expr);

  // ── Pupil manual (dari sensor gyro/accelerometer) ────────
  // x: -12..12, y: -5..5
  void  setPupilOffset(float x, float y);

  // ── Auto idle (pupil gerak random sendiri) ───────────────
  void  setAutoIdle(bool enabled);

  // ── Auto blink ───────────────────────────────────────────
  void  setAutoBlink(bool enabled,
                     uint16_t minMs = 2000,
                     uint16_t maxMs = 5000);

  // ── Trigger blink sekali ─────────────────────────────────
  void  blink();

  // ── Mode auto (ekspresi ganti sendiri dari waktu ke waktu) ─
  void  setAutoMode(bool enabled, uint32_t intervalMs = 6000);

  // ── Shake / pat detection helper ─────────────────────────
  // panggil ini dari IMU callback lo, library yang urus ekspresinya
  void  onShake();    // → DIZZY
  void  onPat();      // → LOVE
  void  onIdle(uint32_t idleMs);  // panggil tiap loop, kasih tahu sudah diam berapa ms

private:
  Adafruit_SSD1306 _display;
  uint8_t _addr, _rst;

  MochiExpression _expr      = EXPR_HAPPY;
  MochiExpression _prevExpr  = EXPR_HAPPY;

  // pupil
  float  _pupilX = 0, _pupilY = 0;
  float  _targetX = 0, _targetY = 0;
  bool   _autoIdle    = true;
  uint32_t _idleTimer = 0;
  uint32_t _idleLast  = 0;

  // blink
  bool     _autoBlink  = true;
  uint16_t _blinkMinMs = 2000, _blinkMaxMs = 5000;
  uint32_t _nextBlink  = 3000;
  uint32_t _blinkStart = 0;
  bool     _blinking   = false;

  // dizzy
  float    _dizzyAngle = 0;

  // heart / star pulse
  uint32_t _animTimer  = 0;

  // auto mode
  bool     _autoMode   = false;
  uint32_t _autoMs     = 6000;
  uint32_t _autoLast   = 0;
  uint8_t  _autoIdx    = 0;
  const MochiExpression _autoExprs[5] = {
    EXPR_HAPPY, EXPR_NORMAL, EXPR_CURIOUS, EXPR_BORED, EXPR_SLEEPY
  };

  // idle timeout
  uint32_t _userIdleMs  = 0;
  bool     _inBoredState = false;

  // special effect timer
  uint32_t _effectEnd  = 0;
  MochiExpression _returnExpr = EXPR_HAPPY;

  // ── Internal draw ─────────────────────────────────────────
  void  _drawFrame();
  void  _drawEye(int16_t cx, int16_t cy,
                 const ExprConfig& cfg,
                 float blinkFrac,
                 float px, float py);
  void  _drawEyeShape(int16_t cx, int16_t cy,
                      int16_t w, int16_t h);
  void  _drawArchClip(int16_t cx, int16_t cy, int16_t w, int16_t h);
  void  _drawHalfClip(int16_t cx, int16_t cy, int16_t w, int16_t h);
  void  _drawPupil(int16_t cx, int16_t cy, uint8_t r, const ExprConfig& cfg);
  void  _drawBrow(int16_t cx, int16_t cy, bool angry, bool sad, float px);
  void  _drawSmile(int16_t cx, int16_t cy, bool frown, float px, float py);
  void  _drawSpiral(int16_t cx, int16_t cy, float angle, uint8_t r);
  void  _drawHeart(int16_t cx, int16_t cy, uint8_t scale);
  void  _drawStar(int16_t cx, int16_t cy, uint8_t r);
  void  _drawZZ(int16_t x, int16_t y);
  void  _ellipseFill(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color);
  float _lerp(float a, float b, float t) { return a + (b - a) * t; }

  const ExprConfig& _getCfg(MochiExpression e) const;

  static const ExprConfig _cfgs[];
};

#include "MochiEyes.h"

// ── Tabel ekspresi ────────────────────────────────────────
const ExprConfig MochiEyes::_cfgs[] = {
  // openH arch   half  smile  frown  angryBrow sadBrow dizzy heart  star  oval  zz    pupilR
  { 18,   true,  false, true,  false, false,    false,  false,false, false,false,false, 5 }, // HAPPY
  { 18,   false, false, false, false, false,    false,  false,false, false,false,false, 5 }, // NORMAL
  { 20,   false, false, false, false, false,    false,  false,false, false,false,false, 6 }, // CURIOUS
  { 12,   false, true,  false, false, false,    false,  false,false, false,false,false, 4 }, // BORED
  { 16,   false, false, false, true,  true,     false,  false,false, false,false,false, 5 }, // ANGRY
  { 18,   false, false, false, false, false,    false,  true, false, false,false,false, 5 }, // DIZZY
  { 20,   false, false, true,  false, false,    false,  false,true,  false,false,false, 6 }, // LOVE
  {  8,   false, true,  false, false, false,    false,  false,false, false,false,true,  4 }, // SLEEPY
  { 22,   false, false, false, false, false,    false,  false,false, false,true, false, 7 }, // SURPRISED
  { 22,   true,  false, true,  false, false,    false,  false,false, true, false,false, 6 }, // EXCITED
  { 14,   false, false, false, true,  false,    true,   false,false, false,false,false, 5 }, // SAD
};

const ExprConfig& MochiEyes::_getCfg(MochiExpression e) const {
  return _cfgs[(int)e];
}

// ── Constructor ───────────────────────────────────────────
MochiEyes::MochiEyes(uint8_t sda, uint8_t scl, uint8_t addr, uint8_t rst)
  : _display(SCREEN_W, SCREEN_H, &Wire, rst), _addr(addr), _rst(rst)
{
  (void)sda; (void)scl; // Wire.begin() dilakukan user
}

bool MochiEyes::begin() {
  if (!_display.begin(SSD1306_SWITCHCAPVCC, _addr)) return false;
  _display.clearDisplay();
  _display.display();
  _nextBlink = millis() + random(_blinkMinMs, _blinkMaxMs);
  return true;
}

// ── Public API ────────────────────────────────────────────
void MochiEyes::setExpression(MochiExpression expr) {
  _expr = expr;
  _inBoredState = false;
}

void MochiEyes::setPupilOffset(float x, float y) {
  _autoIdle = false;
  _pupilX = constrain(x, -12.0f, 12.0f);
  _pupilY = constrain(y, -5.0f, 5.0f);
}

void MochiEyes::setAutoIdle(bool enabled) { _autoIdle = enabled; }

void MochiEyes::setAutoBlink(bool enabled, uint16_t minMs, uint16_t maxMs) {
  _autoBlink = enabled;
  _blinkMinMs = minMs;
  _blinkMaxMs = maxMs;
}

void MochiEyes::blink() {
  if (!_blinking) {
    _blinking = true;
    _blinkStart = millis();
  }
}

void MochiEyes::setAutoMode(bool enabled, uint32_t intervalMs) {
  _autoMode  = enabled;
  _autoMs    = intervalMs;
  _autoLast  = millis();
}

void MochiEyes::onShake() {
  _returnExpr = _expr;
  _expr       = EXPR_DIZZY;
  _effectEnd  = millis() + 3000;
}

void MochiEyes::onPat() {
  _returnExpr = _expr;
  _expr       = EXPR_LOVE;
  _effectEnd  = millis() + 3000;
}

void MochiEyes::onIdle(uint32_t idleMs) {
  _userIdleMs = idleMs;

  // >5 detik diam → curious
  if (idleMs > 5000 && idleMs < 15000 && _expr == EXPR_HAPPY) {
    _expr = EXPR_CURIOUS;
  }
  // >15 detik → bored
  if (idleMs > 15000 && (  _expr == EXPR_HAPPY
                          || _expr == EXPR_NORMAL
                          || _expr == EXPR_CURIOUS)) {
    _expr = EXPR_BORED;
    _inBoredState = true;
  }
  // >30 detik → sleepy
  if (idleMs > 30000 && _inBoredState) {
    _expr = EXPR_SLEEPY;
  }
  // reset kalau diam-nya pendek
  if (idleMs < 1000 && (_expr == EXPR_BORED || _expr == EXPR_SLEEPY || _expr == EXPR_CURIOUS)) {
    _expr = EXPR_HAPPY;
    _inBoredState = false;
  }
}

// ── Update utama ──────────────────────────────────────────
void MochiEyes::update() {
  uint32_t now = millis();

  // Kembalikan ekspresi setelah efek selesai
  if (_effectEnd && now > _effectEnd) {
    _expr = _returnExpr;
    _effectEnd = 0;
  }

  // Auto mode ekspresi
  if (_autoMode && now - _autoLast > _autoMs) {
    _autoLast = now;
    _autoIdx = (_autoIdx + 1) % 5;
    _expr = _autoExprs[_autoIdx];
  }

  // Auto idle pupil
  if (_autoIdle) {
    if (now - _idleLast > random(1800, 3200)) {
      _idleLast = now;
      _targetX  = (random(0, 1000) / 1000.0f - 0.5f) * 14.0f;
      _targetY  = (random(0, 1000) / 1000.0f - 0.5f) * 6.0f;
    }
    _pupilX = _lerp(_pupilX, _targetX, 0.07f);
    _pupilY = _lerp(_pupilY, _targetY, 0.07f);
  }

  // Dizzy angle
  if (_expr == EXPR_DIZZY) _dizzyAngle += 0.1f;
  _animTimer++;

  // Auto blink
  if (_autoBlink && !_blinking && now > _nextBlink) {
    _blinking  = true;
    _blinkStart = now;
    _nextBlink = now + random(_blinkMinMs, _blinkMaxMs);
  }

  _drawFrame();
}

// ── Draw frame ────────────────────────────────────────────
void MochiEyes::_drawFrame() {
  _display.clearDisplay();

  const ExprConfig& cfg = _getCfg(_expr);

  // Blink fraction 0..1
  float blinkFrac = 0.0f;
  if (_blinking) {
    uint32_t elapsed = millis() - _blinkStart;
    if      (elapsed < 80)  blinkFrac = elapsed / 80.0f;
    else if (elapsed < 140) blinkFrac = 1.0f;
    else if (elapsed < 220) blinkFrac = 1.0f - (elapsed - 140) / 80.0f;
    else                    _blinking = false;
  }

  // Shake saat dizzy
  int8_t shakeX = 0;
  if (_expr == EXPR_DIZZY)
    shakeX = (int8_t)(sin(_animTimer * 0.3f) * 4);

  int16_t lEyeX = 38 + shakeX;
  int16_t rEyeX = 90 + shakeX;
  int16_t eyeY  = 28;

  // Alis
  _drawBrow(lEyeX, eyeY - 14, cfg.angryBrow, cfg.sadBrow, -_pupilX);
  _drawBrow(rEyeX, eyeY - 14, cfg.angryBrow, cfg.sadBrow,  _pupilX);

  // Mata
  _drawEye(lEyeX, eyeY, cfg, blinkFrac, _pupilX, _pupilY);
  _drawEye(rEyeX, eyeY, cfg, blinkFrac, _pupilX, _pupilY);

  // Mulut
  if (cfg.smile) _drawSmile(64 + shakeX, 50, false, _pupilX * 0.3f, _pupilY * 0.3f);
  if (cfg.frown) _drawSmile(64 + shakeX, 50, true,  _pupilX * 0.3f, _pupilY * 0.3f);

  // ZZZ
  if (cfg.zzAnim) _drawZZ(100, 14);

  _display.display();
}

void MochiEyes::_drawEye(int16_t cx, int16_t cy,
                          const ExprConfig& cfg,
                          float blinkFrac,
                          float px, float py)
{
  int16_t eyeW = cfg.ovalEye ? 14 : 18;
  int16_t eyeH = (int16_t)(cfg.openH * (1.0f - blinkFrac));
  if (eyeH < 1) { _display.drawFastHLine(cx - eyeW/2, cy, eyeW, WHITE); return; }

  if (cfg.dizzyAnim) {
    _drawSpiral(cx + (int16_t)px, cy + (int16_t)py, _dizzyAngle, 7);
    _display.drawEllipse(cx, cy, eyeW/2, eyeH/2, WHITE);
    return;
  }
  if (cfg.heartPupil) {
    _display.drawEllipse(cx, cy, eyeW/2, eyeH/2, WHITE);
    uint8_t pulse = 4 + (uint8_t)(sin(_animTimer * 0.15f) + 0.5f);
    _drawHeart(cx + (int16_t)px, cy + (int16_t)py, pulse);
    return;
  }
  if (cfg.starPupil) {
    _display.drawEllipse(cx, cy, eyeW/2, eyeH/2, WHITE);
    _drawStar(cx + (int16_t)px, cy + (int16_t)py, 5);
    return;
  }

  // Outline mata
  _display.drawEllipse(cx, cy, eyeW/2, eyeH/2, WHITE);

  // Happy arch — pangkas atas, gambar arc
  if (cfg.arch && eyeH > 4) {
    _display.fillRect(cx - eyeW/2 - 1, cy - eyeH/2, eyeW + 2, eyeH/2 - 1, BLACK);
    _display.drawFastHLine(cx - eyeW/2, cy - eyeH/2, eyeW, WHITE);
  }

  // Half closed — pangkas atas
  if (cfg.half && eyeH > 2) {
    _display.fillRect(cx - eyeW/2 - 1, cy - eyeH/2, eyeW + 2, eyeH/2, BLACK);
    _display.drawFastHLine(cx - eyeW/2, cy, eyeW, WHITE);
  }

  // Pupil
  uint8_t pr = cfg.pupilR;
  if (cfg.half) pr = max(2, (int)pr - 2);
  int16_t ppx = cx + (int16_t)px;
  int16_t ppy = cy + (int16_t)py + (cfg.half ? 2 : 0);
  if (eyeH > (int16_t)(pr * 2)) {
    _ellipseFill(ppx, ppy, pr, min((int)pr, (int)(eyeH/2) - 1), WHITE);
    _display.fillRect(ppx + 1, ppy - 1, 2, 2, BLACK); // highlight
  }
}

void MochiEyes::_drawBrow(int16_t cx, int16_t cy, bool angry, bool sad, float px) {
  if (!angry && !sad) return;
  for (int i = 0; i < 14; i++) {
    float slope = angry ? -0.4f : 0.4f;
    int16_t x = cx - 7 + i;
    int16_t y = cy + (int16_t)(slope * i + px * 0.2f);
    _display.drawPixel(x, y,     WHITE);
    _display.drawPixel(x, y + 1, WHITE);
  }
}

void MochiEyes::_drawSmile(int16_t cx, int16_t cy, bool frown, float px, float py) {
  int16_t r = 12;
  int16_t ox = cx + (int16_t)px;
  int16_t oy = cy + (int16_t)py;
  for (int a = 10; a <= 170; a += 2) {
    float rad = a * PI / 180.0f;
    float flip = frown ? -1.0f : 1.0f;
    int16_t ex = ox + (int16_t)(cos(rad) * r);
    int16_t ey = oy + (int16_t)(sin(rad) * r * flip);
    _display.drawPixel(ex, ey,     WHITE);
    _display.drawPixel(ex, ey + 1, WHITE);
  }
}

void MochiEyes::_drawSpiral(int16_t cx, int16_t cy, float angle, uint8_t r) {
  int16_t px0 = cx, py0 = cy;
  for (float t = 0.05f; t <= 4.0f; t += 0.12f) {
    float rr = r * t / 4.0f;
    float a  = t * PI * 1.5f + angle;
    int16_t px1 = cx + (int16_t)(cos(a) * rr);
    int16_t py1 = cy + (int16_t)(sin(a) * rr);
    _display.drawLine(px0, py0, px1, py1, WHITE);
    px0 = px1; py0 = py1;
  }
}

void MochiEyes::_drawHeart(int16_t cx, int16_t cy, uint8_t scale) {
  for (int dy = -(int)scale; dy <= (int)scale; dy++) {
    for (int dx = -(int)scale; dx <= (int)scale; dx++) {
      float nx = (float)dx / scale;
      float ny = (float)dy / scale;
      float v  = (nx*nx + ny*ny - 1.0f);
      if (v*v*v - nx*nx*ny*ny*ny <= 0)
        _display.drawPixel(cx + dx, cy + dy, WHITE);
    }
  }
}

void MochiEyes::_drawStar(int16_t cx, int16_t cy, uint8_t r) {
  for (int i = 0; i < 5; i++) {
    float a1 = (i * 72 - 90) * PI / 180.0f;
    float a2 = ((i + 0.5f) * 72 - 90) * PI / 180.0f;
    int16_t ox = cx + (int16_t)(cos(a1) * r);
    int16_t oy = cy + (int16_t)(sin(a1) * r);
    int16_t ix = cx + (int16_t)(cos(a2) * r * 0.4f);
    int16_t iy = cy + (int16_t)(sin(a2) * r * 0.4f);
    _display.drawLine(cx, cy, ox, oy, WHITE);
    _display.drawLine(ox, oy, ix, iy, WHITE);
  }
}

void MochiEyes::_drawZZ(int16_t x, int16_t y) {
  uint8_t phase = (_animTimer / 20) % 3;
  for (int i = 0; i <= (int)phase; i++) {
    uint8_t sz = 3 - i;
    int16_t ox = x + i * 5, oy = y - i * 4;
    _display.drawFastHLine(ox,          oy,           sz * 2, WHITE);
    _display.drawLine(ox + sz*2, oy, ox, oy + sz*2,           WHITE);
    _display.drawFastHLine(ox,          oy + sz * 2,  sz * 2, WHITE);
  }
}

void MochiEyes::_ellipseFill(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color) {
  for (int16_t dy = -ry; dy <= ry; dy++) {
    float ratio = (float)(dy * dy) / (float)(ry * ry);
    if (ratio > 1.0f) continue;
    int16_t hw = (int16_t)(sqrt(1.0f - ratio) * rx);
    _display.drawFastHLine(cx - hw, cy + dy, hw * 2 + 1, color);
  }
}

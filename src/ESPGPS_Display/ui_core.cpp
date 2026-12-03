#include "ui_core.h"
#include <stdarg.h>
#include <stdio.h>

namespace ui {

namespace {
// 1x1 canvas used to read advance widths without drawing.
class MeasureCanvas : public GFXcanvas1 {
 public:
  MeasureCanvas() : GFXcanvas1(1, 1) { setTextWrap(false); }
};
}  // namespace

int16_t baselineShift(const GFXfont* font) {
  if (!font || '0' < font->first || '0' > font->last) return 0;
  const GFXglyph& g = font->glyph['0' - font->first];
  const int16_t bottom = int16_t(g.yOffset) + int16_t(g.height);
  // Normal fonts end at most a pixel or two below the baseline.
  return bottom > int16_t(g.height) / 4 ? int16_t(g.height) / 2 : 0;
}

Bounds measure(Adafruit_GFX& gfx, const GFXfont* font, const char* text) {
  Bounds b = {0, 0, 0, 0};
  if (!text || !text[0]) return b;
  gfx.setFont(font);
  gfx.setTextWrap(false);
  gfx.getTextBounds(text, 0, 0, &b.x, &b.y, &b.width, &b.height);
  b.y -= baselineShift(font);
  return b;
}

int16_t advance(Adafruit_GFX&, const GFXfont* font, const char* text) {
  static MeasureCanvas canvas;
  canvas.setFont(font);
  canvas.setCursor(0, 0);
  if (text) canvas.print(text);
  return canvas.getCursorX();
}

void drawInkAt(Adafruit_GFX& gfx, const GFXfont* font, const char* text,
               const Bounds& b, int16_t x, int16_t y) {
  gfx.setFont(font);
  gfx.setCursor(x - b.x, y - b.y - baselineShift(font));
  gfx.print(text);
}

void drawAt(Adafruit_GFX& gfx, const GFXfont* font, const char* text,
            int16_t x, int16_t baseline) {
  gfx.setFont(font);
  gfx.setCursor(x, baseline - baselineShift(font));
  gfx.print(text);
}

bool drawChecked(Adafruit_GFX& gfx, const char* text, const GFXfont* font,
                 int16_t x, int16_t baseline, const Box& limit) {
  if (!text) return true;
  gfx.setFont(font);
  baseline -= baselineShift(font);
  int16_t bx, by;
  uint16_t w, h;
  gfx.getTextBounds(text, x, baseline, &bx, &by, &w, &h);
  if (bx < limit.left || by < limit.top || bx + w > limit.right || by + h > limit.bottom)
    return failf("text '%s' outside [%d,%d,%d,%d]: [%d,%d,%u,%u]", text, limit.left,
                 limit.top, limit.right, limit.bottom, bx, by, w, h);
  gfx.setCursor(x, baseline);
  gfx.print(text);
  return true;
}

bool fail(const char* what) {
  Serial.print("ERROR: ");
  Serial.println(what);
  return false;
}

bool failf(const char* format, ...) {
  char buf[160];
  va_list args;
  va_start(args, format);
  vsnprintf(buf, sizeof(buf), format, args);
  va_end(args);
  return fail(buf);
}

void Value::format(char* out, size_t size) const {
  if (!size) return;
  if (text) {
    snprintf(out, size, "%s", text);
  } else if (decimals >= 0) {
    snprintf(out, size, "%.*f", decimals, double(number));
  } else {
    out[0] = '\0';
  }
}

Str& Str::add(const char* s) {
  if (!s) return *this;
  size_t n = strlen(buf);
  snprintf(buf + n, sizeof(buf) - n, "%s", s);
  return *this;
}
Str& Str::add(char c) {
  const char s[2] = {c, '\0'};
  return add(s);
}
Str& Str::add(long v) {
  char t[16];
  snprintf(t, sizeof(t), "%ld", v);
  return add(t);
}
Str& Str::add(const Value& v) {
  char t[24];
  v.format(t, sizeof(t));
  return add(t);
}
Str& Str::fixed(double v, uint8_t decimals) {
  char t[24];
  snprintf(t, sizeof(t), "%.*f", decimals, v);
  return add(t);
}

}  // namespace ui

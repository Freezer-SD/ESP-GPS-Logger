#pragma once
// ESPGPS_Display - core helpers shared by all templates.
//
// Templates never use fixed panel sizes: every position, font and margin
// comes from the active ui::Panel (see ui_panel.h). The helpers below measure
// and place text relative to boxes so that templates can fit content instead
// of hard-coding coordinates.

#include <Arduino.h>
#include <Adafruit_GFX.h>

#ifndef GxEPD_BLACK
#define GxEPD_BLACK 0x0000
#endif
#ifndef GxEPD_WHITE
#define GxEPD_WHITE 0xFFFF
#endif

namespace ui {

constexpr uint16_t kBlack = GxEPD_BLACK;
constexpr uint16_t kWhite = GxEPD_WHITE;

struct Box {
  int16_t left, top, right, bottom;  // right/bottom are exclusive
};

struct Bounds {
  int16_t x, y;       // offset of the ink relative to the cursor
  uint16_t width, height;
};

// Ink bounds of `text` drawn with `font` at cursor (0,0).
Bounds measure(Adafruit_GFX& gfx, const GFXfont* font, const char* text);
// Fonts with digits taller than a GFX glyph offset allows (> ~120 px) are
// generated with their glyphs moved down; this returns that shift (0 for all
// other fonts). measure() and the draw helpers correct for it, so the text
// still sits on the baseline that is passed in.
int16_t baselineShift(const GFXfont* font);
// Cursor x position after printing `text` from x=0 (advance width).
int16_t advance(Adafruit_GFX& gfx, const GFXfont* font, const char* text);

// Draws `text` with its ink top-left corner at (x, y).
void drawInkAt(Adafruit_GFX& gfx, const GFXfont* font, const char* text,
               const Bounds& b, int16_t x, int16_t y);
// Draws `text` at a cursor position (x = pen start, y = baseline).
void drawAt(Adafruit_GFX& gfx, const GFXfont* font, const char* text,
            int16_t x, int16_t baseline);

// Draws `text` at cursor (x, baseline) after checking that the ink stays
// inside `limit`. Reports and returns false when it does not fit.
bool drawChecked(Adafruit_GFX& gfx, const char* text, const GFXfont* font,
                 int16_t x, int16_t baseline, const Box& limit);

// Error reporting used by all templates (Serial at 115200).
bool fail(const char* what);
bool failf(const char* format, ...);

// ---------------------------------------------------------------------------
// Values. Content definitions pass numbers plus the number of decimals; the
// templates format them. A text override is used for states like "MISS".
struct Value {
  float number = 0;
  int8_t decimals = -1;      // -1: no value
  const char* text = nullptr;

  bool present() const { return text ? text[0] != '\0' : decimals >= 0; }
  // Writes the display text into `out` (always NUL-terminated).
  void format(char* out, size_t size) const;
};
inline Value num(float v, int8_t decimals) { Value r; r.number = v; r.decimals = decimals; return r; }
inline Value text(const char* t) { Value r; r.text = t; return r; }
inline Value none() { return Value(); }

// Small fixed-capacity string builder for composing labels and values.
struct Str {
  char buf[48] = {};
  Str() {}
  Str(const char* s) { add(s); }
  Str& add(const char* s);
  Str& add(char c);
  Str& add(long v);
  Str& add(const Value& v);
  Str& fixed(double v, uint8_t decimals);
  const char* c_str() const { return buf; }
  operator const char*() const { return buf; }
};

}  // namespace ui

#pragma once
// ESPGPS_Display - layout engine.
//
// Screens are described in rows and columns on the 2.13" reference panel
// (250 x 122). Reference sizes are scaled to the active panel; text heights
// are given as a reference cap height (height of a digit) and every text gets
// the largest font of the panel's font set that fits its cell.
//
//   Rect body = refRect(0, 0, 250, 107);             // reference pixels
//   Rect r[3];
//   splitRows(body, {ref(21), part(), part()}, r);   // header + two rows
//
//   const Column cols[] = {{fit()}, {part()}, {fit(), Align::Right}};
//   Table t(r[1], cols, 3, 1, Style{13});            // cap 13 on the 2.13"
//   t.set(0, 0, "AVG:");
//   t.set(0, 2, num(57.21, 2));
//   t.render(gfx);

#include <initializer_list>
#include "ui_panel.h"

namespace ui {

constexpr int16_t kRefWidth = 250;
constexpr int16_t kRefHeight = 122;

struct Rect {
  int16_t x, y, w, h;
  Rect() : x(0), y(0), w(0), h(0) {}
  Rect(int16_t x_, int16_t y_, int16_t w_, int16_t h_) : x(x_), y(y_), w(w_), h(h_) {}
  int16_t right() const { return x + w; }
  int16_t bottom() const { return y + h; }
};

enum class Align : uint8_t { Left, Center, Right };
enum class VAlign : uint8_t {
  Middle,  // digit height centred in the box, descenders may hang below
  Bottom,  // lowest ink on the box bottom (shared baseline in a row)
  Top      // digit tops on the box top
};

// ---------------------------------------------------------------------------
// Pixel shift against ghosting: all screens move `shift` reference pixels to
// the right and are laid out `range` reference pixels narrower, so nothing
// is cut off. setShift(0, 0) (default) uses the full width.
void setShift(int16_t shift, int16_t range);

// Reference units -> panel pixels.
int16_t refX(int16_t v);        // horizontal size
int16_t refY(int16_t v);        // vertical
int16_t refS(int16_t v);        // sizes that must keep their shape (smaller axis factor)
Rect refRect(int16_t x, int16_t y, int16_t w, int16_t h);  // includes the shift
Rect panelRect();
// Shrinks a rect by reference margins.
Rect inset(const Rect& r, int16_t left, int16_t top, int16_t right, int16_t bottom);

// Sizes for splitting a rect into rows or columns.
struct Size {
  enum Kind : uint8_t { Ref, Part, Pct, Fit, Cap };
  Kind kind;
  int16_t value;
};
inline Size ref(int16_t v) { return {Size::Ref, v}; }        // reference pixels
inline Size part(int16_t w = 1) { return {Size::Part, w}; }  // share of what is left
inline Size pct(int16_t p) { return {Size::Pct, p}; }        // percent of the rect
inline Size fit() { return {Size::Fit, 0}; }                 // tables: width of the content
inline Size capw(int16_t p) { return {Size::Cap, p}; }       // tables: percent of the font cap height

// Splits r top-to-bottom / left-to-right. `gap` is in reference pixels.
// Returns false when the fixed sizes do not fit.
bool splitRows(const Rect& r, std::initializer_list<Size> sizes, Rect* out, int16_t gap = 0);
bool splitCols(const Rect& r, std::initializer_list<Size> sizes, Rect* out, int16_t gap = 0);

// ---------------------------------------------------------------------------
// Fonts.

// Largest font of `family` with a cap height <= maxCap pixels that has glyphs
// for every character of `text`; nullptr if there is none.
const GFXfont* pickFont(Family family, int16_t maxCap, const char* text);
// Cap height (digit height) of a font in pixels.
int16_t capHeight(const GFXfont* font);
// Distinct cap heights <= maxCap of the active font set, largest first.
uint8_t capSteps(int16_t maxCap, int16_t* out, uint8_t max);
// Fonts drawn since the last reset (used to find the fonts a new panel needs).
void resetFontUsage();
uint8_t fontsUsed(const GFXfont** out, uint8_t max);

// ---------------------------------------------------------------------------
// Text.

struct Style {
  uint8_t cap = 0;      // reference cap height; 0: as large as the boxes allow
  uint8_t minCap = 0;   // reference; content that needs smaller text fails
  VAlign valign = VAlign::Middle;
  Style() {}
  Style(uint8_t c, uint8_t m = 0, VAlign v = VAlign::Middle) : cap(c), minCap(m), valign(v) {}
};

// A set of texts in boxes that share one font size. Texts can be smaller
// (`scale` percent) or of another family.
class TextGroup {
 public:
  static constexpr uint8_t kMax = 36;
  explicit TextGroup(const Style& style = Style()) : style_(style) {}

  TextGroup& add(const Rect& box, const char* text, Align align = Align::Left,
                 Family family = Family::Bold, uint8_t scale = 100);
  void clear() { count_ = 0; }
  // Limits the cap height in pixels (e.g. to match another screen).
  void limitCap(int16_t px) { limit_ = px; }

  bool tryCap(Adafruit_GFX& gfx, int16_t cap);  // fonts for one size step
  bool fit(Adafruit_GFX& gfx);                  // largest step that fits
  void draw(Adafruit_GFX& gfx) const;
  // fit + draw; reports `what` when it does not fit.
  bool render(Adafruit_GFX& gfx, const char* what);

  int16_t cap() const { return cap_; }                // chosen step
  int16_t baseline(uint8_t item) const { return baselineIn(items_[item].box); }
  int16_t baselineIn(const Rect& box) const;          // after fit
  const GFXfont* font(uint8_t item) const { return items_[item].font; }

 private:
  struct Item {
    Rect box;
    const char* text;
    Align align;
    Family family;
    uint8_t scale;
    const GFXfont* font;
    Bounds ink;
  };
  int16_t maxCapPx() const;
  Item items_[kMax];
  uint8_t count_ = 0;
  Style style_;
  int16_t limit_ = 0;
  int16_t cap_ = 0, inkCap_ = 0, descent_ = 0;
};

// Columns of a table. Widths: ref/pct/part, fit() = widest text of the
// column, capw() = relative to the chosen font (icons).
struct Column {
  Size width;
  Align align;
  Family family;
  uint8_t scale;  // font size relative to the table font, percent
  uint8_t gap;    // gap before this column, percent of cap; 255 = the table's gap
  Column(Size w = part(), Align a = Align::Left, Family f = Family::Bold, uint8_t s = 100,
         uint8_t g = 255)
      : width(w), align(a), family(f), scale(s), gap(g) {}
};

// Rows x columns of text with one font size for the whole table. Rows have
// equal height. Empty fit() columns take no space.
class Table {
 public:
  static constexpr uint8_t kMaxCols = 12, kMaxRows = 8;
  Table(const Rect& area, const Column* cols, uint8_t colCount, uint8_t rowCount,
        const Style& style = Style(), uint8_t gapPercent = 30);

  void set(uint8_t row, uint8_t col, const char* text);
  void set(uint8_t row, uint8_t col, const Value& value);
  void limitCap(int16_t px) { group_.limitCap(px); limit_ = px; }

  bool fit(Adafruit_GFX& gfx);
  void draw(Adafruit_GFX& gfx) const { group_.draw(gfx); }
  bool render(Adafruit_GFX& gfx, const char* what);

  int16_t cap() const { return group_.cap(); }
  Rect cell(uint8_t row, uint8_t col) const;
  int16_t baseline(uint8_t row) const;

 private:
  bool layout(Adafruit_GFX& gfx, int16_t cap);
  Rect area_;
  const Column* cols_;
  uint8_t colCount_, rowCount_;
  Style style_;
  uint8_t gapPercent_;
  int16_t limit_ = 0;
  const char* text_[kMaxRows][kMaxCols] = {};
  char pool_[480];
  uint16_t used_ = 0;
  int16_t colX_[kMaxCols] = {}, colW_[kMaxCols] = {};
  Rect rows_[kMaxRows];
  TextGroup group_;
};

// Screen areas shared by the templates: body above the footer, footer.
Rect bodyRect();
Rect footerRect();

// Draws a filled bar of `percent` (0..100) of the rect width.
void drawBar(Adafruit_GFX& gfx, const Rect& r, int8_t percent);

}  // namespace ui

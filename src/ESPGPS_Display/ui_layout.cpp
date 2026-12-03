#include <string.h>
#include "ui_layout.h"
#include "ui_font_sets.h"

namespace ui {


// ---------------------------------------------------------------------------
// Scaling.
namespace {

int16_t scaleRound(int32_t v, int32_t num, int32_t den) {
  return int16_t((v * num + (v >= 0 ? den / 2 : -den / 2)) / den);
}

}  // namespace

namespace {
int16_t gShift = 0, gRange = 0;  // reference pixels
// Usable width in panel pixels (full width minus the shift range).
int16_t usableWidth() {
  return panel().width - scaleRound(gRange, panel().width, kRefWidth);
}
}  // namespace

void setShift(int16_t shift, int16_t range) {
  if (range < 0) range = 0;
  if (shift < 0) shift = 0;
  if (shift > range) shift = range;
  gShift = shift;
  gRange = range;
}

int16_t refX(int16_t v) { return scaleRound(v, usableWidth(), kRefWidth); }
int16_t refY(int16_t v) { return scaleRound(v, panel().height, kRefHeight); }
int16_t refS(int16_t v) {
  // The smaller of the two axis factors keeps shapes and text proportional.
  const int16_t w = usableWidth();
  const Panel& p = panel();
  if (int32_t(w) * kRefHeight <= int32_t(p.height) * kRefWidth) return scaleRound(v, w, kRefWidth);
  return scaleRound(v, p.height, kRefHeight);
}

Rect refRect(int16_t x, int16_t y, int16_t w, int16_t h) {
  Rect r;
  const int16_t dx = scaleRound(gShift, panel().width, kRefWidth);
  r.x = dx + refX(x);
  r.y = refY(y);
  r.w = refX(x + w) - refX(x);
  r.h = refY(y + h) - r.y;
  return r;
}

Rect panelRect() {
  Rect r;
  r.w = panel().width;
  r.h = panel().height;
  return r;
}

Rect inset(const Rect& r, int16_t left, int16_t top, int16_t right, int16_t bottom) {
  Rect o;
  o.x = r.x + refX(left);
  o.y = r.y + refY(top);
  o.w = r.w - refX(left) - refX(right);
  o.h = r.h - refY(top) - refY(bottom);
  return o;
}

namespace {

// Resolves sizes along one axis. Fit/Cap sizes count as zero here.
bool resolve(int16_t total, std::initializer_list<Size> sizes, int16_t gap, bool horizontal,
             int16_t* out) {
  int32_t fixed = 0, parts = 0;
  uint8_t i = 0;
  for (const Size& s : sizes) {
    int16_t v = 0;
    switch (s.kind) {
      case Size::Ref: v = horizontal ? refX(s.value) : refY(s.value); break;
      case Size::Pct: v = int16_t(int32_t(total) * s.value / 100); break;
      case Size::Part: parts += s.value; break;
      default: break;
    }
    out[i++] = v;
    fixed += v;
  }
  if (i > 1) fixed += int32_t(gap) * (i - 1);
  int32_t rest = total - fixed;
  if (rest < 0) return false;
  // Distribute the rest over the parts with cumulative rounding.
  int32_t done = 0, given = 0;
  i = 0;
  for (const Size& s : sizes) {
    if (s.kind == Size::Part && parts > 0) {
      done += s.value;
      const int32_t until = rest * done / parts;
      out[i] = int16_t(until - given);
      given = until;
    }
    i++;
  }
  return true;
}

}  // namespace

bool splitRows(const Rect& r, std::initializer_list<Size> sizes, Rect* out, int16_t gap) {
  int16_t h[16];
  if (sizes.size() > 16) return false;
  const int16_t g = refY(gap);
  const bool ok = resolve(r.h, sizes, g, false, h);
  int16_t y = r.y;
  for (uint8_t i = 0; i < sizes.size(); i++) {
    out[i] = {r.x, y, r.w, h[i]};
    y += h[i] + g;
  }
  return ok;
}

bool splitCols(const Rect& r, std::initializer_list<Size> sizes, Rect* out, int16_t gap) {
  int16_t w[16];
  if (sizes.size() > 16) return false;
  const int16_t g = refX(gap);
  const bool ok = resolve(r.w, sizes, g, true, w);
  int16_t x = r.x;
  for (uint8_t i = 0; i < sizes.size(); i++) {
    out[i] = {x, r.y, w[i], r.h};
    x += w[i] + g;
  }
  return ok;
}

// ---------------------------------------------------------------------------
// Font set of the active panel, sorted per family from large to small.
namespace {

struct LadderFont {
  const GFXfont* font;
  Family family;
  int16_t cap;
};
#ifndef UI_MAX_FONTS
#define UI_MAX_FONTS 64  // shared set + panel extras
#endif
constexpr uint16_t kLadderMax = UI_MAX_FONTS;
LadderFont gLadder[kLadderMax];
uint16_t gLadderCount = 0;
const Panel* gLadderPanel = nullptr;

constexpr uint8_t kUsageMax = 48;
const GFXfont* gUsed[kUsageMax];
uint8_t gUsedCount = 0;

const GFXglyph* glyphOf(const GFXfont* f, char c) {
  const uint8_t u = uint8_t(c);
  if (u < f->first || u > f->last) return nullptr;
  return &f->glyph[u - f->first];
}

int16_t measureCap(const GFXfont* f) {
  for (char c : {'0', 'H', 'M'}) {
    const GFXglyph* g = glyphOf(f, c);
    if (g && g->height) return g->height;
  }
  return f->yAdvance * 7 / 10;
}

bool covers(const GFXfont* f, const char* text) {
  for (const char* p = text; *p; p++) {
    if (*p == '\n') continue;
    const GFXglyph* g = glyphOf(f, *p);
    if (!g) return false;
    if (*p != ' ' && g->width == 0 && g->xAdvance == 0) return false;
  }
  return true;
}

void addFont(const FontEntry& e) {
  if (!e.font) return;
  const int16_t cap = measureCap(e.font);
  // One font per family, size and character range.
  for (uint16_t i = 0; i < gLadderCount; i++) {
    const LadderFont& l = gLadder[i];
    if (l.font == e.font) return;
    if (l.family == e.family && l.cap == cap && l.font->first == e.font->first &&
        l.font->last == e.font->last)
      return;
  }
  if (gLadderCount >= kLadderMax) return;
  // Insert sorted: family, then cap descending.
  uint16_t pos = gLadderCount;
  while (pos > 0) {
    const LadderFont& prev = gLadder[pos - 1];
    if (uint8_t(prev.family) < uint8_t(e.family) ||
        (prev.family == e.family && prev.cap >= cap))
      break;
    gLadder[pos] = prev;
    pos--;
  }
  gLadder[pos] = {e.font, e.family, cap};
  gLadderCount++;
}

void ensureLadder() {
  const Panel* p = &panel();
  if (gLadderPanel == p) return;
  gLadderCount = 0;
  for (uint16_t i = 0; i < fontsets::kShared.count; i++) addFont(fontsets::kShared.fonts[i]);
  if (p->extraFonts)
    for (uint16_t i = 0; i < p->extraFonts->count; i++) addFont(p->extraFonts->fonts[i]);
  gLadderPanel = p;
}

void noteUsed(const GFXfont* f) {
  for (uint8_t i = 0; i < gUsedCount; i++)
    if (gUsed[i] == f) return;
  if (gUsedCount < kUsageMax) gUsed[gUsedCount++] = f;
}

}  // namespace

int16_t capHeight(const GFXfont* font) { return font ? measureCap(font) : 0; }

const GFXfont* pickFont(Family family, int16_t maxCap, const char* text) {
  ensureLadder();
  for (uint8_t pass = 0; pass < 2; pass++) {
    const Family f = pass ? Family::Bold : family;
    for (uint16_t i = 0; i < gLadderCount; i++) {
      const LadderFont& l = gLadder[i];
      if (l.family == f && l.cap <= maxCap && covers(l.font, text)) return l.font;
    }
    if (family == Family::Bold) break;  // other families fall back to bold
  }
  return nullptr;
}

uint8_t capSteps(int16_t maxCap, int16_t* out, uint8_t max) {
  ensureLadder();
  uint8_t n = 0;
  for (uint16_t i = 0; i < gLadderCount && n < max; i++) {
    const int16_t c = gLadder[i].cap;
    if (c > maxCap) continue;
    bool seen = false;
    for (uint8_t j = 0; j < n; j++) seen |= out[j] == c;
    if (!seen) out[n++] = c;
  }
  // Sort descending (the ladder is sorted per family already; keep it safe).
  for (uint8_t i = 1; i < n; i++)
    for (uint8_t j = i; j > 0 && out[j] > out[j - 1]; j--) {
      const int16_t t = out[j];
      out[j] = out[j - 1];
      out[j - 1] = t;
    }
  return n;
}

void resetFontUsage() { gUsedCount = 0; }

uint8_t fontsUsed(const GFXfont** out, uint8_t max) {
  uint8_t n = 0;
  for (; n < gUsedCount && n < max; n++) out[n] = gUsed[n];
  return n;
}

// ---------------------------------------------------------------------------
// TextGroup.

TextGroup& TextGroup::add(const Rect& box, const char* text, Align align, Family family,
                          uint8_t scale) {
  if (count_ < kMax) items_[count_++] = {box, text ? text : "", align, family, scale, nullptr, {}};
  return *this;
}

int16_t TextGroup::maxCapPx() const {
  int16_t m = style_.cap ? refS(style_.cap) : 1000;
  if (limit_ > 0 && limit_ < m) m = limit_;
  return m;
}

bool TextGroup::tryCap(Adafruit_GFX& gfx, int16_t cap) {
  int16_t inkCap = 0, above = 0, descent = 0;
  for (uint8_t i = 0; i < count_; i++) {
    Item& it = items_[i];
    it.font = nullptr;
    if (!it.text[0]) continue;
    const int16_t want = it.scale >= 100 ? cap : int16_t(int32_t(cap) * it.scale / 100);
    it.font = pickFont(it.family, want, it.text);
    if (!it.font) return false;
    it.ink = measure(gfx, it.font, it.text);
    if (it.ink.width > it.box.w) return false;
    const int16_t below = it.ink.y + int16_t(it.ink.height);
    if (below > descent) descent = below;
    if (-it.ink.y > above) above = -it.ink.y;
    const int16_t c = capHeight(it.font);
    if (c > inkCap) inkCap = c;
  }
  // The ink must fit the box height; descenders may use half of their depth
  // outside the box (e.g. into the gap to the next row).
  const int16_t need = above + descent - descent / 2;
  for (uint8_t i = 0; i < count_; i++)
    if (items_[i].font && need > items_[i].box.h) return false;
  cap_ = cap;
  inkCap_ = inkCap;
  descent_ = descent;
  return true;
}

bool TextGroup::fit(Adafruit_GFX& gfx) {
  int16_t steps[128];
  const uint8_t n = capSteps(maxCapPx(), steps, 128);
  const int16_t minCap = style_.minCap ? refS(style_.minCap) : 1;
  for (uint8_t i = 0; i < n; i++) {
    if (steps[i] < minCap) break;
    if (tryCap(gfx, steps[i])) return true;
  }
  return false;
}

int16_t TextGroup::baselineIn(const Rect& box) const {
  switch (style_.valign) {
    case VAlign::Bottom: return box.bottom() - descent_;
    case VAlign::Top: return box.y + inkCap_;
    default: return box.y + (box.h + inkCap_ + 1) / 2;
  }
}

void TextGroup::draw(Adafruit_GFX& gfx) const {
  gfx.setTextColor(kBlack);
  gfx.setTextWrap(false);
  for (uint8_t i = 0; i < count_; i++) {
    const Item& it = items_[i];
    if (!it.font) continue;
    int16_t x;
    switch (it.align) {
      case Align::Right: {
        x = it.box.right() - it.ink.x - int16_t(it.ink.width);
        // Numbers: align on the digit cell, not the ink, so "57.21" (narrow
        // last '1') lines up with "61.67" in a column.
        const size_t n = strlen(it.text);
        const char last = n ? it.text[n - 1] : 0;
        if (last >= '0' && last <= '9') {
          const Bounds z = measure(gfx, it.font, "0");
          const int16_t pad = advance(gfx, it.font, "0") - (z.x + int16_t(z.width));
          const int16_t xd = it.box.right() + pad - advance(gfx, it.font, it.text);
          if (xd + it.ink.x >= it.box.x) x = xd;  // stays inside the box
        }
        break;
      }
      case Align::Center: x = it.box.x + (it.box.w - int16_t(it.ink.width)) / 2 - it.ink.x; break;
      default: x = it.box.x - it.ink.x; break;
    }
    gfx.setFont(it.font);
    gfx.setCursor(x, baselineIn(it.box) - baselineShift(it.font));
    gfx.print(it.text);
    noteUsed(it.font);
  }
}

bool TextGroup::render(Adafruit_GFX& gfx, const char* what) {
  if (!fit(gfx)) return failf("%s does not fit.", what);
  draw(gfx);
  return true;
}

// ---------------------------------------------------------------------------
// Table.

Table::Table(const Rect& area, const Column* cols, uint8_t colCount, uint8_t rowCount,
             const Style& style, uint8_t gapPercent)
    : area_(area),
      cols_(cols),
      colCount_(colCount > kMaxCols ? kMaxCols : colCount),
      rowCount_(rowCount > kMaxRows ? kMaxRows : rowCount),
      style_(style),
      gapPercent_(gapPercent),
      group_(style) {}

void Table::set(uint8_t row, uint8_t col, const char* text) {
  if (row >= rowCount_ || col >= colCount_ || !text) return;
  const size_t n = strlen(text) + 1;
  if (used_ + n > sizeof(pool_)) return;
  memcpy(pool_ + used_, text, n);
  text_[row][col] = pool_ + used_;
  used_ += n;
}

void Table::set(uint8_t row, uint8_t col, const Value& value) {
  char t[24];
  value.format(t, sizeof(t));
  set(row, col, t);
}

bool Table::layout(Adafruit_GFX& gfx, int16_t cap) {
  const int16_t gap = max<int16_t>(1, int16_t(int32_t(cap) * gapPercent_ / 100));
  int32_t fixed = 0, parts = 0;
  uint8_t used = 0;
  for (uint8_t c = 0; c < colCount_; c++) {
    const Column& col = cols_[c];
    int16_t w = 0;
    switch (col.width.kind) {
      case Size::Ref: w = refX(col.width.value); break;
      case Size::Pct: w = int16_t(int32_t(area_.w) * col.width.value / 100); break;
      case Size::Cap: w = int16_t(int32_t(cap) * col.width.value / 100); break;
      case Size::Part: parts += col.width.value; break;
      case Size::Fit:
        for (uint8_t r = 0; r < rowCount_; r++) {
          const char* t = text_[r][c];
          if (!t || !t[0]) continue;
          const int16_t want = col.scale >= 100 ? cap : int16_t(int32_t(cap) * col.scale / 100);
          const GFXfont* f = pickFont(col.family, want, t);
          if (!f) return false;
          const Bounds b = measure(gfx, f, t);
          w = max<int16_t>(w, b.width);
        }
        break;
    }
    colW_[c] = w;
    fixed += w;
    if (w > 0 || col.width.kind == Size::Part) used++;
  }
  auto gapBefore = [&](uint8_t c) -> int16_t {
    const uint8_t g = cols_[c].gap;
    return g == 255 ? gap : int16_t(int32_t(cap) * g / 100);
  };
  {
    bool first = true;
    for (uint8_t c = 0; c < colCount_; c++) {
      const bool takes = colW_[c] > 0 || cols_[c].width.kind == Size::Part;
      if (takes && !first) fixed += gapBefore(c);
      if (takes) first = false;
    }
  }
  (void)used;
  const int32_t rest = area_.w - fixed;
  if (rest < 0) return false;
  int32_t done = 0, given = 0;
  for (uint8_t c = 0; c < colCount_; c++) {
    if (cols_[c].width.kind != Size::Part || parts == 0) continue;
    done += cols_[c].width.value;
    const int32_t until = rest * done / parts;
    colW_[c] = int16_t(until - given);
    given = until;
  }
  int16_t x = area_.x;
  bool first = true;
  for (uint8_t c = 0; c < colCount_; c++) {
    const bool takes = colW_[c] > 0 || cols_[c].width.kind == Size::Part;
    if (takes && !first) x += gapBefore(c);
    colX_[c] = x;
    x += colW_[c];
    if (takes) first = false;
  }
  for (uint8_t r = 0; r < rowCount_; r++) {
    const int16_t y0 = area_.y + int16_t(int32_t(area_.h) * r / rowCount_);
    const int16_t y1 = area_.y + int16_t(int32_t(area_.h) * (r + 1) / rowCount_);
    rows_[r] = {area_.x, y0, area_.w, int16_t(y1 - y0)};
  }
  group_.clear();
  for (uint8_t r = 0; r < rowCount_; r++)
    for (uint8_t c = 0; c < colCount_; c++) {
      const char* t = text_[r][c];
      if (!t || !t[0]) continue;
      group_.add(cell(r, c), t, cols_[c].align, cols_[c].family, cols_[c].scale);
    }
  return group_.tryCap(gfx, cap);
}

bool Table::fit(Adafruit_GFX& gfx) {
  int16_t maxCap = style_.cap ? refS(style_.cap) : 1000;
  if (limit_ > 0 && limit_ < maxCap) maxCap = limit_;
  int16_t steps[128];
  const uint8_t n = capSteps(maxCap, steps, 128);
  const int16_t minCap = style_.minCap ? refS(style_.minCap) : 1;
  for (uint8_t i = 0; i < n; i++) {
    if (steps[i] < minCap) break;
    if (layout(gfx, steps[i])) return true;
  }
  return false;
}

bool Table::render(Adafruit_GFX& gfx, const char* what) {
  if (!fit(gfx)) return failf("%s does not fit.", what);
  draw(gfx);
  return true;
}

Rect Table::cell(uint8_t row, uint8_t col) const {
  const Rect& r = rows_[row < rowCount_ ? row : 0];
  return {colX_[col], r.y, colW_[col], r.h};
}

int16_t Table::baseline(uint8_t row) const { return group_.baselineIn(rows_[row]); }

void drawBar(Adafruit_GFX& gfx, const Rect& r, int8_t percent) {
  if (percent <= 0) return;
  if (percent > 100) percent = 100;
  gfx.fillRect(r.x, r.y, int16_t(int32_t(r.w) * percent / 100), r.h, kBlack);
}

}  // namespace ui

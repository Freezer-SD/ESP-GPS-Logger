// Speed screens. Areas are 2.13" reference pixels (250 x 122); the speed and
// parameter texts get the largest font that fits their area on each panel.
#include "ui_templates.h"
#include "ui_layout.h"

namespace ui {
namespace {

// Reference areas.
const int16_t kParamValueCap = 25;   // Font 0 values (label 68 %)
const int16_t kLargeValueCap = 35;   // Font 1 values (label 50 %)
const uint8_t kDecimalScale = 60;    // ".8" next to a large integer part

Rect speedArea() { return refRect(0, 47, 249, 73); }  // below a parameter header

// "36.8" in one font, centred.
bool drawWholeSpeed(Adafruit_GFX& gfx, const Rect& box, const Value& speed) {
  char t[16];
  speed.format(t, sizeof(t));
  TextGroup g(Style(0, 20, VAlign::Bottom));
  g.add(box, t, Align::Center, Family::Wide);
  return g.render(gfx, "speed");
}

// "36" large and ".8" smaller on the same baseline, left aligned. Texts
// without a decimal point are drawn in one piece; other texts (MISS) centred.
// clearTop (reference y): for 100 and up the number is as wide as the screen,
// so it then starts below this line to keep the corner (parameter, clock) free.
bool drawSplitValue(Adafruit_GFX& gfx, const Rect& area, const Value& value, const char* what,
                    int16_t clearTop = -1) {
  char t[16];
  value.format(t, sizeof(t));
  const char* dot = strchr(t, '.');
  const size_t wholeDigits = (dot ? size_t(dot - t) : strlen(t)) - size_t(t[0] == '-');
  Rect box = area;
  if (wholeDigits >= 3 && clearTop >= 0 && refY(clearTop) > box.y) {
    box.h -= refY(clearTop) - box.y;
    box.y = refY(clearTop);
  }
  const bool numeric = strspn(t, "0123456789.-") == strlen(t);
  if (!numeric) {
    TextGroup g(Style(0, 9));
    g.add(box, t, Align::Center);
    return g.render(gfx, what);
  }
  static const Column kCols[] = {Column(fit()), Column(fit(), Align::Left, Family::Wide, kDecimalScale),
                                 Column(part())};
  Table tb(box, kCols, 3, 1, Style(0, 20, VAlign::Bottom), 0);
  char whole[16];
  if (dot) {
    const size_t n = size_t(dot - t);
    memcpy(whole, t, n);
    whole[n] = '\0';
    tb.set(0, 0, whole);
    // Three or more whole digits (100 and up): the decimals are dropped, so
    // the whole number keeps the large font.
    if (wholeDigits < 3) tb.set(0, 1, dot);
  } else {
    tb.set(0, 0, t);
  }
  return tb.render(gfx, what);
}

bool drawTime(Adafruit_GFX& gfx, const Rect& box, const char* time, uint8_t cap) {
  if (!time || !time[0]) return true;
  TextGroup g(Style(cap, 6));
  g.add(box, time, Align::Right);
  return g.render(gfx, "time");
}

// Label + value pairs in one row: [label value] ... [label value].
bool drawPairs(Adafruit_GFX& gfx, const Rect& area, const SpeedParam* left, const SpeedParam* right,
               uint8_t cap, uint8_t labelScale) {
  const Column cols[] = {Column(fit(), Align::Left, Family::Bold, labelScale), Column(fit()),
                         Column(part()),
                         Column(fit(), Align::Left, Family::Bold, labelScale),
                         Column(fit(), Align::Right)};
  Table t(area, cols, 5, 1, Style(cap, 9, VAlign::Bottom), 25);
  if (left) {
    t.set(0, 0, left->label);
    t.set(0, 1, left->value);
  }
  if (right) {
    t.set(0, 3, right->label);
    t.set(0, 4, right->value);
  }
  return t.render(gfx, "speed parameters");
}

// Font 0 (and Font 1 with a detail line): pairs, bar or detail, time, speed.
bool drawParameterScreen(Adafruit_GFX& gfx, const SpeedScreen& s, const char* time) {
  bool ok = drawPairs(gfx, refRect(0, 0, 250, 25), &s.left,
                      s.layout == SpeedLayout::Single ? nullptr : &s.right, kParamValueCap, 70);
  ok &= drawTime(gfx, refRect(150, 24, 98, 12), time, 11);
  if (s.layout == SpeedLayout::ParametersDetail) {
    if (!s.detail) return fail("speed detail is missing.");
    TextGroup d(Style(17, 9, VAlign::Bottom));
    d.add(refRect(3, 26, 175, 24), s.detail);
    ok &= d.render(gfx, "speed detail");
  } else {
    drawBar(gfx, refRect(0, 32, 180, 8), s.progress);
  }
  return drawWholeSpeed(gfx, speedArea(), s.speed) && ok;
}

// Font 1: one large value or two values, thin bar, speed.
bool drawLargeValueScreen(Adafruit_GFX& gfx, const SpeedScreen& s) {
  const Rect header = refRect(0, 0, 250, 36);
  bool ok;
  if (s.layout == SpeedLayout::Single) {
    static const Column kCols[] = {Column(fit(), Align::Left, Family::Bold, 57), Column(part()),
                                   Column(fit(), Align::Right)};
    Table t(header, kCols, 3, 1, Style(kLargeValueCap, 13, VAlign::Bottom), 12);
    t.set(0, 0, s.left.label);
    t.set(0, 2, s.left.value);
    ok = t.render(gfx, "speed parameter");
  } else {
    ok = drawPairs(gfx, header, &s.left, &s.right, kLargeValueCap, 57);
  }
  drawBar(gfx, refRect(0, 41, 240, 5), s.progress);
  return drawWholeSpeed(gfx, speedArea(), s.speed) && ok;
}

// Small value with its label under it, top right. An empty parameter draws
// nothing; a value without label (the clock) only the value.
bool drawCornerParam(Adafruit_GFX& gfx, int16_t top, const SpeedParam& p) {
  if (!p.value.present() && !(p.label && p.label[0])) return true;
  const Str value = Str().add(p.value);
  TextGroup v(Style(17, 9, VAlign::Bottom));
  v.add(refRect(165, top, 83, 18), value, Align::Right);
  bool ok = v.render(gfx, "speed parameter value");
  if (p.label && p.label[0]) {
    TextGroup l(Style(11, 6, VAlign::Bottom));
    l.add(refRect(150, top + 20, 98, 13), p.label, Align::Right);
    ok &= l.render(gfx, "speed parameter label");
  }
  return ok;
}

// Large: very large split speed, parameter top right, optional bar along the
// top. With the bar the speed starts below it, so the bar decides how large
// the speed can be.
bool drawBigSpeedScreen(Adafruit_GFX& gfx, const SpeedScreen& s, bool bar) {
  bool ok;
  if (bar) {
    drawBar(gfx, refRect(2, 2, 245, 8), s.progress);
    ok = drawSplitValue(gfx, refRect(0, 12, 244, 109), s.speed, "speed", 45);
    ok &= drawCornerParam(gfx, 11, s.param);
  } else {
    ok = drawSplitValue(gfx, refRect(0, 1, 244, 120), s.speed, "speed", 34);
    ok &= drawCornerParam(gfx, 0, s.param);
  }
  return ok;
}

// C: speed only. D/E: bar and clock along the top.
bool drawSpeedOnly(Adafruit_GFX& gfx, const SpeedScreen& s) {
  return drawSplitValue(gfx, refRect(0, 10, 244, 109), s.speed, "speed");
}

bool drawTopProgress(Adafruit_GFX& gfx, const SpeedScreen& s) {
  const Rect timeBox = refRect(165, 1, 83, 17);
  TextGroup tg(Style(17, 9, VAlign::Bottom));
  if (s.time) tg.add(timeBox, s.time, Align::Right);
  bool ok = tg.fit(gfx);
  if (ok) tg.draw(gfx);
  Rect bar = refRect(0, 1, 245, 6);
  if (s.time && ok) {
    const Bounds b = measure(gfx, tg.font(0), s.time);
    const int16_t timeLeft = timeBox.right() - int16_t(b.width);
    bar.w = min<int16_t>(bar.w, timeLeft - refX(4));
  }
  drawBar(gfx, bar, s.progress);
  return drawSplitValue(gfx, refRect(0, 10, 244, 111), s.speed, "speed", 19) && ok;
}

}  // namespace

bool drawSpeed(Adafruit_GFX& gfx, const SpeedScreen& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  if (s.progress > 100) return fail("speed progress exceeds 100 percent.");
  bool ok;
  if (s.layout == SpeedLayout::SpeedOnly) {
    ok = drawSpeedOnly(gfx, s);
  } else if (s.layout == SpeedLayout::TopProgress) {
    ok = drawTopProgress(gfx, s);
  } else {
    switch (s.style) {
      case SpeedStyle::Font0: ok = drawParameterScreen(gfx, s, s.time); break;
      case SpeedStyle::Font1:
        ok = s.layout == SpeedLayout::ParametersDetail ? drawParameterScreen(gfx, s, nullptr)
                                                       : drawLargeValueScreen(gfx, s);
        break;
      default: ok = drawBigSpeedScreen(gfx, s, s.bar); break;
    }
  }
  drawScreenTag(gfx, s.tag);
  return ok;
}

}  // namespace ui

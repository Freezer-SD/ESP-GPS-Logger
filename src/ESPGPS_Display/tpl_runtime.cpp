// Footer, status and sleep screens. All positions are 2.13" reference
// pixels (250 x 122); fonts are chosen per panel from the cap heights.
#include "ui_templates.h"
#include "ui_layout.h"
#include "ui_assets.h"

namespace ui {

void beginScreen(Adafruit_GFX& gfx) {
  gfx.fillScreen(kWhite);
  gfx.setTextColor(kBlack);
  gfx.setTextWrap(false);
}

// Footer 18 px: text cap 13 like the old FreeSansBold 9pt footer.
Rect bodyRect() { return refRect(0, 0, 250, 104); }
Rect footerRect() { return refRect(0, 104, 250, 18); }

// ---------------------------------------------------------------------------
// Footer: time, date | GPS + satellites | storage, battery.
namespace {

// All footer icons: cap + 2 high, bottom row on the baseline.
int16_t iconHeight(int16_t cap) { return cap + 2; }

void drawBatteryIcon(Adafruit_GFX& gfx, const Rect& cell, int16_t baseline, int16_t cap,
                     int8_t level) {
  const int16_t h = iconHeight(cap);
  const int16_t top = baseline + 1 - h;
  const int16_t nubH = max<int16_t>(1, h / 6);
  const int16_t nubW = max<int16_t>(2, cell.w * 2 / 5);
  gfx.fillRect(cell.x + (cell.w - nubW) / 2, top, nubW, nubH, kBlack);
  gfx.drawRect(cell.x, top + nubH, cell.w, h - nubH, kBlack);
  const int16_t pad = cell.w >= 8 ? 2 : 1;
  const int16_t inner = h - nubH - 2 * pad;
  if (level < 0) level = 0;
  if (level > 100) level = 100;
  const int16_t fill = int16_t((int32_t(inner) * level + 50) / 100);  // fills from the bottom
  gfx.fillRect(cell.x + pad, top + nubH + pad + inner - fill, cell.w - 2 * pad, fill, kBlack);
}

void drawSdIcon(Adafruit_GFX& gfx, const Rect& cell, int16_t baseline, int16_t cap) {
  const int16_t w = cell.w - 1, h = iconHeight(cap) - 1;
  const int16_t x = cell.x, y = baseline - h;
  const int16_t corner = max<int16_t>(2, w * 2 / 5);
  gfx.drawLine(x, y, x + w - corner, y, kBlack);
  gfx.drawLine(x + w - corner, y, x + w, y + corner, kBlack);
  gfx.drawLine(x + w, y + corner, x + w, y + h, kBlack);
  gfx.drawLine(x + w, y + h, x, y + h, kBlack);
  gfx.drawLine(x, y + h, x, y, kBlack);
  const int16_t contactH = max<int16_t>(1, h / 6);
  for (int16_t cx = x + 2; cx < x + w - corner; cx += 2)
    gfx.drawFastVLine(cx, y + 2, contactH, kBlack);
  const int16_t barH = max<int16_t>(1, h / 5);
  gfx.fillRect(x + 2, y + h - 1 - barH, w - 3, barH, kBlack);
}

// Signal bars like a phone: three bars of rising height on the baseline,
// `level` of them filled, the others as an outline. Sized to the cell.
void drawSignalBars(Adafruit_GFX& gfx, const Rect& cell, int16_t baseline, int16_t cap,
                    int8_t level) {
  const int16_t bw = max<int16_t>(2, (cell.w - 2) / 3), full = iconHeight(cap);
  const int16_t x = cell.x + (cell.w - (3 * bw + 2)) / 2;
  for (int8_t i = 0; i < 3; i++) {
    const int16_t h = max<int16_t>(3, int16_t(full * (i + 1) / 3));
    const int16_t bx = x + i * (bw + 1), by = baseline + 1 - h;
    if (i < level) gfx.fillRect(bx, by, bw, h, kBlack);
    else gfx.drawRect(bx, by, bw, h, kBlack);
  }
}

// WiFi symbol: a dot and two arcs in a 90 degree fan, the outer arc on the
// top row. `level` 1..3 = dot, inner arc, outer arc filled; the parts that
// are off are a 1 px line (no grey on e-paper).
void drawWifiIcon(Adafruit_GFX& gfx, const Rect& cell, int16_t baseline, int16_t cap,
                  int8_t level) {
  const int16_t h = iconHeight(cap);
  const int16_t dot = max<int16_t>(2, h / 6);                 // dot radius
  const int16_t R = h - 1 - dot;                              // outer radius
  const int16_t half = int16_t(int32_t(R) * 707 / 1000);      // half width of the fan
  const int16_t cx = cell.x + half, cy = baseline - dot;      // left-aligned in the cell
  const int16_t step = max<int16_t>(3, (R - dot) / 2);        // arc spacing
  const int16_t t = max<int16_t>(2, step - 1);               // thick arcs, 1 px apart
  if (level >= 1) gfx.fillCircle(cx, cy, dot, kBlack);
  else gfx.drawCircle(cx, cy, dot, kBlack);
  for (int8_t k = 0; k < 2; k++) {
    const int16_t outer = R - (1 - k) * step, inner = outer - t + 1;
    const bool on = level >= k + 2;
    for (int16_t dy = -outer; dy <= 0; dy++)
      for (int16_t dx = -outer; dx <= outer; dx++) {
        if (abs(dx) > -dy) continue;                          // 90 degree fan
        const int32_t d2 = int32_t(dx) * dx + int32_t(dy) * dy;
        bool px;
        if (on) px = d2 >= int32_t(inner) * inner && d2 <= int32_t(outer) * outer + outer / 2;
        else {  // 1 px line in the middle of the band
          const int32_t m = 2 * ((outer + inner) / 2);        // 2 * mid radius
          px = 4 * d2 >= (m - 1) * (m - 1) && 4 * d2 < (m + 1) * (m + 1);
        }
        if (px) gfx.drawPixel(cx + dx, cy + dy, kBlack);
      }
  }
}

}  // namespace

namespace {
// One footer layout; withDate adds the date after the time (only used when
// there is no GPS or WiFi group, e.g. on the sleep screens).
// Returns the cap it got (0: does not fit); draws only when draw is set and
// the cap is at least minCap.
int16_t footerLayout(Adafruit_GFX& gfx, const Footer& f, bool withDate, bool draw,
                     int16_t minCap = 0) {
  const Rect area = inset(footerRect(), 1, 0, 1, 0);
  char sats[6] = "";
  if (f.gps && f.satellites >= 0) snprintf(sats, sizeof(sats), "%d", f.satellites);
  // Time [date] | GPS or WiFi | storage | battery, cap 13 (the old 9pt
  // footer). Icons are cap + 2 high.
  Column cols[12];
  uint8_t n = 0, cDate = 0xFF, cGps = 0xFF, cSats = 0xFF, cSat = 0xFF, cWifi = 0xFF,
          cWifiIcon = 0xFF, cStore = 0xFF, cSd = 0xFF;
  const uint8_t cTime = n++;
  cols[cTime] = Column(fit());
  if (withDate) cols[cDate = n++] = Column(fit());
  cols[n++] = Column(part());
  if (f.wifi) {  // WiFi replaces the GPS group
    cols[cWifi = n++] = Column(fit(), Align::Right);
    cols[cWifiIcon = n++] = Column(capw(135), Align::Left, Family::Bold, 100, 20);
  } else if (f.gps) {
    cols[cGps = n++] = Column(fit(), Align::Right);
    if (sats[0]) {
      cols[cSats = n++] = Column(fit(), Align::Right);
      cols[cSat = n++] = Column(capw(100), Align::Left, Family::Bold, 100, 20);  // signal bars
    }
  }
  if (f.storage) {
    cols[cStore = n++] = Column(fit(), Align::Right);
    cols[cSd = n++] = Column(capw(75), Align::Left, Family::Bold, 100, 20);
  }
  const uint8_t cBatt = n++, cBattIcon = n++;
  cols[cBatt] = Column(fit(), Align::Right);
  cols[cBattIcon] = Column(capw(75), Align::Left, Family::Bold, 100, 20);

  Table t(area, cols, n, 1, Style(13, 8), 60);  // 60 % between groups, 20 % text-icon
  t.set(0, cTime, f.time);
  if (cDate != 0xFF) t.set(0, cDate, f.date);
  if (cWifi != 0xFF) t.set(0, cWifi, f.wifi);
  if (cGps != 0xFF) t.set(0, cGps, f.gps);
  if (cSats != 0xFF) t.set(0, cSats, sats);
  if (f.storage) t.set(0, cStore, f.storage);
  t.set(0, cBatt, f.battery);
  if (!t.fit(gfx)) return 0;
  if (!draw || t.cap() < minCap) return t.cap();
  t.draw(gfx);
  const int16_t b = t.baseline(0), cap = t.cap();
  if (cSat != 0xFF) drawSignalBars(gfx, t.cell(0, cSat), b, cap, f.gpsLevel);
  if (cWifiIcon != 0xFF) drawWifiIcon(gfx, t.cell(0, cWifiIcon), b, cap, f.wifiLevel);
  if (cSd != 0xFF) drawSdIcon(gfx, t.cell(0, cSd), b, cap);
  drawBatteryIcon(gfx, t.cell(0, cBattIcon), b, cap, f.batteryLevel);
  return cap;
}
}  // namespace

bool drawFooter(Adafruit_GFX& gfx, const Footer& f) {
  const bool date = f.date && f.date[0] && f.time && f.time[0] && !f.gps && !f.wifi;
  // The date only when it does not make the footer text smaller.
  if (date) {
    const int16_t plain = footerLayout(gfx, f, false, false);
    if (plain && footerLayout(gfx, f, true, false) >= plain)
      return footerLayout(gfx, f, true, true) > 0;
  }
  if (footerLayout(gfx, f, false, true) > 0) return true;
  return fail("footer does not fit.");
}

void drawScreenTag(Adafruit_GFX& gfx, char tag) {
  if (tag == ' ' || !tag) return;
  const char t[2] = {tag, '\0'};
  TextGroup g(Style(7, 5, VAlign::Bottom));
  g.add(refRect(236, 110, 13, 11), t, Align::Right);
  g.render(gfx, "screen tag");
}

namespace {
// Single-text group in its own stack frame (keeps the caller's stack small).
__attribute__((noinline)) bool renderText(Adafruit_GFX& gfx, const Style& st, const Rect& r,
                                          const char* text, Align align, const char* what,
                                          Family family = Family::Bold) {
  TextGroup g(st);
  g.add(r, text, align, family);
  return g.render(gfx, what);
}

__attribute__((unused, noinline)) bool renderLines(Adafruit_GFX& gfx, const Rect* boxes,
                                           const StatusScreen& s) {
  TextGroup lines(Style(12, 6));
  for (uint8_t i = 0; i < 4; i++) {
    if (!s.lines[i]) continue;
    const bool bold = s.emphasis & (1 << i);
    lines.add(inset(boxes[i], 3, 0, 2, 0), s.lines[i], Align::Left,
              bold ? Family::Bold : Family::Regular);
  }
  return lines.render(gfx, "status lines");
}

__attribute__((noinline)) bool renderSleepTable(Adafruit_GFX& gfx, const Rect& r,
                                                const SleepScreen& s) {
  // Values right aligned (decimal points under each other), with a few
  // pixels after the label, also for the widest label and value.
  static const Column kCols[] = {
      Column(fit()), Column(fit(), Align::Right, Family::Bold, 100, 30), Column(part()),
      Column(fit()), Column(fit(), Align::Right, Family::Bold, 100, 30)};
  Table t(r, kCols, 5, 6, Style(13, 7), 15);
  for (uint8_t i = 0; i < 6; i++) {
    t.set(i, 0, s.rows[i].label1);
    t.set(i, 1, s.rows[i].value1);
    t.set(i, 3, s.rows[i].label2);
    t.set(i, 4, s.rows[i].value2);
  }
  return t.render(gfx, "sleep table");
}

}  // namespace

// ---------------------------------------------------------------------------
// Status: header "ESP-GPS" | title (+ WiFi signal) centred | logo column;
// below it up to four lines. Sizes follow the old firmware for readability:
// normal lines cap 13 bold (FreeSansBold 9pt), bold lines up to cap 18
// (FreeSansBold 12pt). The lines are spread over the free height.
namespace {
constexpr int16_t kColW = 46, kColH = 60, kHeadH = 20;

// "ESP-GPS" left, title (+ WiFi signal) centred in the rest. If that does not
// fit at cap 11, the title gets the whole row (the logo already says ESP-GPS).
__attribute__((noinline)) bool renderHeader(Adafruit_GFX& gfx, const StatusScreen& s,
                                            const char* wifi, int8_t wifiLevel) {
  const Rect area = inset(refRect(0, 0, 250 - kColW, kHeadH), 3, 0, 2, 0);
  for (int brand = 1; brand >= 0; brand--) {
    Column cols[6];
    uint8_t n = 0, cTitle, cWifi = 0xFF, cIcon = 0xFF;
    if (brand) cols[n++] = Column(fit());
    cols[n++] = Column(part());
    cols[cTitle = n++] = Column(fit());
    if (wifi) {
      cols[cWifi = n++] = Column(fit());
      cols[cIcon = n++] = Column(capw(130));
    }
    cols[n++] = Column(part());
    Table t(area, cols, n, 1, brand ? Style(13, 11) : Style(13, 9), 35);
    if (brand) t.set(0, 0, "ESP-GPS");
    t.set(0, cTitle, s.title);
    if (wifi) t.set(0, cWifi, wifi);
    if (!t.fit(gfx)) {
      if (brand) continue;
      return fail("status header does not fit.");
    }
    t.draw(gfx);
    if (wifi) drawWifiIcon(gfx, t.cell(0, cIcon), t.baseline(0), t.cap(), wifiLevel);
    return true;
  }
  return false;
}

// One size class of lines (bold lines or normal lines) in its own frame.
__attribute__((noinline)) bool renderLineSet(Adafruit_GFX& gfx, const Rect* boxes,
                                             const StatusScreen& s, bool bold, int16_t cap,
                                             int16_t minCap) {
  TextGroup g{Style(uint8_t(cap), uint8_t(minCap))};
  bool any = false;
  for (uint8_t i = 0; i < 4; i++) {
    if (!s.lines[i] || bool(s.emphasis & (1 << i)) != bold) continue;
    g.add(inset(boxes[i], 3, 0, 2, 0), s.lines[i], Align::Left, Family::Bold);
    any = true;
  }
  return !any || g.render(gfx, bold ? "status bold lines" : "status lines");
}
}  // namespace

bool drawStatus(Adafruit_GFX& gfx, const StatusScreen& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  bool ok = true;
  // WiFi signal goes to the header, next to the title.
  const Footer& foot = s.footer;
  ok &= renderHeader(gfx, s, nullptr, 0);

  // Right column: display type, logo 40, version.
  Rect side[3];
  splitRows(refRect(250 - kColW, 0, kColW, kColH), {ref(8), ref(40), part()}, side);
  const int16_t logo = min(side[1].w, side[1].h);
  drawLogo(gfx, side[1].x + (side[1].w - logo) / 2, side[1].y, uint8_t(logo));
  ok &= renderText(gfx, Style(8, 6), side[2], s.version, Align::Center, "version");
  if (s.display && s.display[0])
    ok &= renderText(gfx, Style(7, 5, VAlign::Top), inset(side[0], 0, 0, 1, 0), s.display,
                     Align::Right, "display");

  // Lines: bold ones cap 18 (else 13), normal ones cap 13; pitch cap + 6.
  uint8_t nBold = 0, nNorm = 0;
  for (uint8_t i = 0; i < 4; i++)
    if (s.lines[i]) (s.emphasis & (1 << i)) ? nBold++ : nNorm++;
  const int16_t avail = 104 - kHeadH;
  int16_t capB = 18;
  while (capB > 13 && nBold * (capB + 6) + nNorm * 19 > avail) capB--;
  int16_t pitchN = 19;
  if (nBold * (capB + 6) + nNorm * pitchN > avail && nNorm) pitchN = (avail - nBold * (capB + 6)) / nNorm;
  const int16_t total = nBold * (capB + 6) + nNorm * pitchN;
  int16_t y = kHeadH + max<int16_t>(0, (avail - total) / 2);
  Rect boxes[4];
  for (uint8_t i = 0; i < 4; i++) {
    if (!s.lines[i]) continue;
    const int16_t h = (s.emphasis & (1 << i)) ? capB + 6 : pitchN;
    const int16_t w = y < kColH ? 250 - kColW : 250;  // keep clear of the logo column
    boxes[i] = refRect(0, y, w, h);
    y += h;
  }
  ok &= renderLineSet(gfx, boxes, s, true, capB, 11);
  ok &= renderLineSet(gfx, boxes, s, false, min<int16_t>(13, pitchN - 5), 9);
  return drawFooter(gfx, foot) && ok;
}

// ---------------------------------------------------------------------------
// Sleep summary: 6 x (label value label value), logos, ID, vertical unit.
bool drawSleep(Adafruit_GFX& gfx, const SleepScreen& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  bool ok = true;
  Rect cols[3], left[2];
  splitCols(bodyRect(), {part(), ref(49), ref(8)}, cols);
  splitRows(cols[0], {ref(91), part()}, left);

  ok &= renderSleepTable(gfx, inset(left[0], 1, 0, 1, 0), s);

  if (s.idFont) {  // fixed font chosen by the content (e.g. a fun font)
    // Centred between the table and the footer text (which starts about
    // 3 reference pixels below the top of the footer): equal space above
    // and below the capitals, for any font.
    const Rect r = inset(left[1], 4, 0, 0, 0);
    int16_t hx, hy;
    uint16_t hw, hh;
    gfx.setFont(s.idFont);
    gfx.getTextBounds("H", 0, 0, &hx, &hy, &hw, &hh);  // capital height: descenders hang below
    const int16_t space = footerRect().y + refY(3) - r.y;
    const int16_t idTop = r.y + (space - int16_t(hh)) / 2;
    drawAt(gfx, s.idFont, s.id, r.x, idTop - hy);
  } else {
    ok &= renderText(gfx, Style(11, 7, VAlign::Bottom), inset(left[1], 4, 0, 0, 0), s.id,
                     Align::Left, "sleep id");
  }

  if (s.showLogos) {
    // Two logo areas of 48 x 48 reference pixels; any bitmap size fits.
    const Bitmap board = s.boardLogo.data ? s.boardLogo : bitmap(kBoardLogo48, 48, 48);
    const Bitmap sail = s.sailLogo.data ? s.sailLogo : bitmap(kSailLogo48, 48, 48);
    const int16_t top = refY(1);
    // Logos made for this panel (44 px on 2.13", 56 px on 2.66") are drawn
    // 1:1 and stay clear of the id text; larger ones are scaled down to the
    // logo area.
    const int16_t size = min<int16_t>(min(cols[1].w, refS(48)),
                                      max(max(board.width, board.height), max(sail.width, sail.height)));
    const int16_t lx = cols[1].x + (cols[1].w - size) / 2;
    // Board and sail logo directly below each other (as in the original
    // sleep screen), so the sail logo stays clear of the id text.
    drawBitmapFit(gfx, lx, top, size, size, board.data, board.width, board.height, board.flags);
    drawBitmapFit(gfx, lx, top + size + 1, size, size, sail.data, sail.width, sail.height, sail.flags);
  }

  // Unit text along the right edge, read bottom to top.
  if (s.unit && s.unit[0]) {
    const uint8_t rotation = gfx.getRotation();
    gfx.setRotation((rotation + 3) & 3);
    // Here x runs from the bottom to the top of the landscape screen and y
    // equals the landscape x.
    const Rect band = {int16_t(panel().height - cols[0].bottom()), cols[2].x, cols[0].h,
                       cols[2].w};
    ok &= renderText(gfx, Style(7, 5), band, s.unit, Align::Center, "unit text", Family::Regular);
    gfx.setRotation(rotation);
  }
  return drawFooter(gfx, s.footer) && ok;
}

}  // namespace ui

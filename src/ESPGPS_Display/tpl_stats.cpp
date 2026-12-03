// Statistics screens. Rows and columns on the 2.13" reference panel; every
// screen takes the largest font that fits its rows on the active panel.
#include "ui_templates.h"
#include "ui_layout.h"

namespace ui {
namespace {

Rect statsBody() { return inset(bodyRect(), 0, 0, 2, 0); }

// Splits the body into `n` equal rows.
void equalRows(Rect* out, uint8_t n) {
  const Rect b = statsBody();
  for (uint8_t i = 0; i < n; i++) {
    const int16_t y0 = b.y + int16_t(int32_t(b.h) * i / n);
    const int16_t y1 = b.y + int16_t(int32_t(b.h) * (i + 1) / n);
    out[i] = {b.x, y0, b.w, int16_t(y1 - y0)};
  }
}

}  // namespace

// Label / value rows (stats 2, 3, C, H, I, J, K).
bool drawStatRows(Adafruit_GFX& gfx, const StatRows& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  if (!s.count || s.count > 4) return fail("statistics need 1 to 4 rows.");
  static const Column kCols[] = {Column(fit()), Column(part()), Column(fit(), Align::Right)};
  Table t(statsBody(), kCols, 3, s.count, Style(0, 9));
  for (uint8_t i = 0; i < s.count; i++) {
    t.set(i, 0, s.rows[i].label);
    t.set(i, 2, s.rows[i].value);
  }
  const bool ok = t.render(gfx, "statistics rows");
  return drawFooter(gfx, s.footer) && ok;
}

// Two 2 s values on the first row, three label/value rows (stats 1, B).
bool drawTwoSecond(Adafruit_GFX& gfx, const TwoSecondScreen& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  Rect rows[4], c[5];
  equalRows(rows, 4);
  const Str last = Str().add(s.last), best = Str().add(s.best);
  Str values[3];
  TextGroup g(Style(0, 9));
  splitCols(rows[0], {pct(14), pct(26), pct(8), pct(14), part()}, c);
  g.add(c[0], s.lastLabel).add(c[1], last, Align::Right);
  g.add(c[3], s.bestLabel).add(c[4], best, Align::Right);
  for (uint8_t i = 0; i < 3; i++) {
    values[i].add(s.rows[i].value);
    splitCols(rows[i + 1], {pct(65), part()}, c);
    g.add(c[0], s.rows[i].label).add(c[1], values[i], Align::Right);
  }
  const bool ok = g.render(gfx, "2 s statistics");
  return drawFooter(gfx, s.footer) && ok;
}

// 10 s average and the five best runs with a clock (stats 4).
bool drawRunsOverview(Adafruit_GFX& gfx, const RunsOverview& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  Rect rows[4], c[5];
  equalRows(rows, 4);
  const Str average = Str().add(s.average);
  Str names[5], runs[5];
  TextGroup g(Style(0, 9));
  splitCols(rows[0], {pct(55), part()}, c);
  g.add(c[0], s.title).add(c[1], average, Align::Right);
  for (uint8_t i = 0; i < 5; i++) {
    names[i].add('R').add(long(i + 1));
    runs[i].add(s.runs[i]);
  }
  for (uint8_t i = 0; i < 3; i++) {
    splitCols(rows[i + 1], {pct(13), pct(31), pct(8), pct(13), part()}, c);
    g.add(c[0], names[i]).add(c[1], runs[i], Align::Right);
    if (i < 2) {
      g.add(c[3], names[i + 3]).add(c[4], runs[i + 3], Align::Right);
    } else {
      splitCols(rows[i + 1], {pct(44), part()}, c);
      g.add(c[1], s.time, Align::Right);
    }
  }
  const bool ok = g.render(gfx, "runs overview");
  return drawFooter(gfx, s.footer) && ok;
}

// Five ranked results: label, rank, "speed @ hh:mm" (stats 5, 8, 9, A, D-G).
namespace {

// Fixed label and rank columns (sized for "500m" and "10:"), so the rank
// numbers and the values stand at the same place on every top 5 screen.
// The rank and the "@" are a smaller font (80 %): the speed and time stand out.
const Column kRankCols[] = {Column(capw(345)),
                            Column(capw(140), Align::Right, Family::Bold, 80),
                            Column(part(), Align::Right, Family::Bold, 100, 60),
                            Column(fit(), Align::Center, Family::Bold, 80, 35),
                            Column(fit(), Align::Right, Family::Bold, 100, 35)};

void fillRanking(Table& t, const char* label, uint8_t firstRank, const RankEntry* entries) {
  for (uint8_t i = 0; i < 5; i++) {
    Str rank, value;
    rank.add(long(firstRank + i)).add(':');
    Str time;
    value.fixed(entries[i].speed, 2);
    time.add(long(entries[i].hour)).add(entries[i].minute < 10 ? ":0" : ":").add(long(entries[i].minute));
    char lab[12];  // without trailing spaces ("500m " -> "500m")
    size_t n = 0;
    for (; label && label[n] && n + 1 < sizeof lab; n++) lab[n] = label[n];
    while (n && lab[n - 1] == ' ') n--;
    lab[n] = 0;
    if (i == 0) t.set(i, 0, lab);  // the label once, on the first row
    t.set(i, 1, rank);
    t.set(i, 2, value);
    t.set(i, 3, "@");
    t.set(i, 4, time);
  }
}

}  // namespace

bool drawRanking(Adafruit_GFX& gfx, const RankScreen& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  Table t(statsBody(), kRankCols, 5, 5, Style(0, 9));
  fillRanking(t, s.label, s.firstRank, s.entries);
  if (s.matchEntries) {
    // Both pages (e.g. Track 1-5 and 6-10) use the font of the tighter one.
    Table other(statsBody(), kRankCols, 5, 5, Style(0, 9));
    fillRanking(other, s.label, s.matchFirstRank, s.matchEntries);
    if (other.fit(gfx)) t.limitCap(other.cap());
  }
  const bool ok = t.render(gfx, "ranking");
  return drawFooter(gfx, s.footer) && ok;
}

// Six rows of two label/value columns with a marker line (stats 6). Both
// halves have the same structure: label | ":" | space | value, the colons of
// a half in one column. The free width is shared equally between the space
// 1 : 3 : 1 between the space before the left values, the space between the
// halves and the space before the right values. A strip on the right edge holds the vertical unit text.
namespace {
constexpr int16_t kUnitStrip = 13, kUnitText = 9;  // reference px: strip incl. 4 px margin, text

// Label without padding and colon ("Prv :" -> "Prv").
void bareLabel(const char* in, char* out, size_t n) {
  size_t k = 0;
  for (; in && in[k] && k + 1 < n; k++) out[k] = in[k];
  out[k] = 0;
  while (k && (out[k - 1] == ' ' || out[k - 1] == ':')) out[--k] = 0;
}
}  // namespace

bool drawDashboard(Adafruit_GFX& gfx, const DashboardScreen& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  static const Column kCols[] = {
      Column(fit(), Align::Left, Family::Mono),                 // 0 label
      Column(fit(), Align::Left, Family::Mono, 100, 15),        // 1 ":"
      Column(part()),                                           // 2 space
      Column(fit(), Align::Right),                              // 3 value
      Column(part(3)),                                          // 4 between halves
      Column(fit(), Align::Left, Family::Mono),                 // 5 label
      Column(fit(), Align::Left, Family::Mono, 100, 15),        // 6 ":"
      Column(part()),                                           // 7 space
      Column(fit(), Align::Right)};                             // 8 value
  // 2 px into the footer's top margin: the mono font needs every row pixel.
  Table t(inset(refRect(0, 0, 250 - kUnitStrip, 106), 1, 0, 0, 0), kCols, 9, 6, Style(16, 7), 25);
  char lab[12];
  for (uint8_t i = 0; i < 6; i++) {
    bareLabel(s.leftLabels[i], lab, sizeof(lab));
    t.set(i, 0, lab);
    t.set(i, 1, ":");
    t.set(i, 3, s.leftValues[i]);
    bareLabel(s.rightLabels[i], lab, sizeof(lab));
    t.set(i, 5, lab);
    t.set(i, 6, ":");
    t.set(i, 8, s.rightValues[i]);
  }
  bool ok = t.render(gfx, "dashboard");
  if (ok) {  // marker under the rank of the current run, left half
    uint8_t marker = 0;
    while (marker < 5 && s.current <= s.ranks[marker]) marker++;
    const int16_t y = t.baseline(marker) + max<int16_t>(1, refS(1));
    const Rect a = t.cell(marker, 0), b = t.cell(marker, 3);
    gfx.fillRect(a.x, y, b.right() - a.x, max<int16_t>(1, refS(1)), kBlack);
  }
  if (s.unit && s.unit[0]) {  // read bottom to top, like the sleep screen
    const uint8_t rotation = gfx.getRotation();
    gfx.setRotation((rotation + 3) & 3);
    const Rect strip = refRect(250 - kUnitText, 0, kUnitText, 104);
    const Rect band = {int16_t(panel().height - strip.bottom()), strip.x, strip.h, strip.w};
    TextGroup g{Style(7, 5)};
    g.add(band, s.unit, Align::Center, Family::Regular);
    ok &= g.render(gfx, "dashboard unit");
    gfx.setRotation(rotation);
  }
  return drawFooter(gfx, s.footer) && ok;
}

// ---------------------------------------------------------------------------
// Runs graph (stats 7).
namespace {

constexpr int kMaxGraphBars = 80;
constexpr int kBarPitchMin = 5;  // pixels per bar incl. gap

struct GraphBar {
  float value;
  int run;
  uint8_t rank;
};
struct GraphBars {
  GraphBar bars[kMaxGraphBars];
  int count = 0;
  int olderCount = 0;
};
struct GraphLabel {
  int16_t x, y, width, height;
  uint8_t rank;
};

// Selects the most recent runs that fit, plus older best runs left of a
// separator.
bool prepareGraphBars(const GraphScreen& s, int graphWidth, int separatorSpace, GraphBars& result) {
  if (s.runCount < 0 || !s.runs || s.runCount >= s.historyCount) return false;
  const int capacity = min(graphWidth / kBarPitchMin, kMaxGraphBars);
  const int separatedCapacity = min((graphWidth - separatorSpace) / kBarPitchMin, kMaxGraphBars);
  if (capacity < 6 || separatedCapacity < 6) return false;
  for (int i = 0; i < 5; i++) {
    if (s.bestRun[i] < -1 || s.bestRun[i] > s.runCount) return false;
    for (int j = 0; j < i; j++)
      if (s.bestRun[i] >= 0 && s.bestRun[i] == s.bestRun[j]) return false;
  }
  int first = max(0, s.runCount - capacity + 1);
  while (true) {
    int missing = 0;
    for (int i = 0; i < 5; i++)
      if (s.bestRun[i] >= 0 && s.bestRun[i] < first) missing++;
    const int available = missing ? separatedCapacity : capacity;
    const int next = max(first, s.runCount - (available - missing) + 1);
    if (next == first) break;
    first = next;
  }
  result.count = 0;
  for (int i = 0; i < 5; i++) {
    if (s.bestRun[i] < 0 || s.bestRun[i] >= first) continue;
    GraphBar bar = {s.best[i], s.bestRun[i], uint8_t(i + 1)};
    int p = result.count;
    while (p > 0 && result.bars[p - 1].run > bar.run) {
      result.bars[p] = result.bars[p - 1];
      p--;
    }
    result.bars[p] = bar;
    result.count++;
  }
  result.olderCount = result.count;
  for (int run = first; run <= s.runCount; run++) {
    uint8_t rank = 0;
    for (int i = 0; i < 5; i++)
      if (s.bestRun[i] == run) rank = i + 1;
    result.bars[result.count++] = {s.runs[run], run, rank};
  }
  return true;
}

bool layoutGraphLabels(Adafruit_GFX& gfx, const GraphBars& bars, const Rect& plot, int barWidth,
                       int barPitch, int separatorSpace, GraphLabel labels[5], int& count,
                       int padding) {
  int labelWidth = 0, labelHeight = 0;
  for (int rank = 1; rank <= 5; rank++) {
    const char t[] = {char('0' + rank), '\0'};
    int16_t x, y;
    uint16_t w, h;
    gfx.getTextBounds(t, 0, 0, &x, &y, &w, &h);
    labelWidth = max(labelWidth, int(w) + 2 * padding);
    labelHeight = max(labelHeight, int(h) + 2 * padding);
  }
  labelWidth = labelHeight = max(labelWidth, labelHeight) | 1;  // round label: odd square
  const int separatorX = plot.x + bars.olderCount * barPitch + separatorSpace / 2;
  count = 0;
  for (int rank = 5; rank >= 1; rank--) {
    for (int i = 0; i < bars.count; i++) {
      if (bars.bars[i].rank != rank) continue;
      const bool older = i < bars.olderCount;
      const int barX = plot.x + i * barPitch + (older ? 0 : separatorSpace);
      int minX = 0;
      int maxX = plot.right() - labelWidth;
      if (separatorSpace) {
        if (older) maxX = min(maxX, separatorX - labelWidth - 1);
        else minX = separatorX + 2;
      }
      if (maxX < minX) return false;
      const int x = max(minX, min(barX + barWidth / 2 - labelWidth / 2, maxX));
      int y = plot.bottom() - labelHeight;
      for (int j = 0; j < count; j++)
        if (x <= labels[j].x + labels[j].width && x + labelWidth >= labels[j].x)
          y = min(y, labels[j].y - labelHeight - 1);
      if (y < plot.y) return false;
      labels[count++] = {int16_t(x), int16_t(y), int16_t(labelWidth), int16_t(labelHeight),
                         uint8_t(rank)};
      break;
    }
  }
  return true;
}

void drawGraphLabel(Adafruit_GFX& gfx, const GraphLabel& l) {
  const char t[] = {char('0' + l.rank), '\0'};
  int16_t x, y;
  uint16_t w, h;
  gfx.getTextBounds(t, 0, 0, &x, &y, &w, &h);
  const int16_t r = l.width / 2;
  gfx.fillCircle(l.x + r, l.y + r, r, kWhite);
  gfx.drawCircle(l.x + r, l.y + r, r, kBlack);
  gfx.setCursor(l.x + (l.width - w + 1) / 2 - x, l.y + (l.height - h + 1) / 2 - y);
  gfx.print(t);
}

}  // namespace

namespace {
// The five best runs spread evenly over the plot width (not over the axis
// labels on the right), each centred in its fifth.
__attribute__((noinline)) bool renderBestLine(Adafruit_GFX& gfx, const GraphScreen& s,
                                              int16_t x0, int16_t x1) {
  TextGroup g{Style(10, 5, VAlign::Bottom)};
  Str v[5];
  const int16_t y = refY(17), h = refY(12);
  for (int i = 0; i < 5; i++) {
    v[i].fixed(s.best[i], 2);
    const int16_t a = x0 + int16_t(int32_t(x1 - x0) * i / 5);
    const int16_t b = x0 + int16_t(int32_t(x1 - x0) * (i + 1) / 5);
    g.add({a, y, int16_t(b - a), h}, v[i], Align::Center);
  }
  return g.render(gfx, "graph best runs");
}
}  // namespace

bool drawGraph(Adafruit_GFX& gfx, const GraphScreen& s) {
  if (!checkTarget(gfx)) return false;
  beginScreen(gfx);
  bool ok = true;
  TextGroup title(Style(13, 7, VAlign::Bottom));
  title.add(refRect(0, 0, 248, 17), s.title);
  ok &= title.render(gfx, "graph title");

  // Scale: 8 minor steps, the top line the first minor value above the best
  // run. Lines on a multiple of `major` are solid and labelled; the others
  // are dotted. Minor/major 5/10 for fast sessions, 2/4 or 1/2 below.
  const int best0 = int(s.best[0]);
  const int minor = best0 >= 40 ? 5 : (best0 >= 16 ? 2 : 1);
  const int major = 2 * minor;
  int maxBar = (best0 / minor + 1) * minor;
  int minBar = maxBar - minor * 8;
  if (minBar < 0) {  // slow or empty data: axis from 0, otherwise zero bars fill the plot
    minBar = 0;
    maxBar = minor * 8;
  }
  // The plot runs up to the widest axis label (cap 10), e.g. "100".
  int16_t labelW = refX(14);
  if (const GFXfont* lf = pickFont(Family::Bold, refS(10), "0123456789")) {
    char t[8];
    snprintf(t, sizeof t, "%d", (maxBar / major) * major);
    labelW = max<int16_t>(labelW, measure(gfx, lf, t).width);
  }
  const int16_t plotRight = refX(250) - labelW - refX(3);
  // The plot starts 1 px below the line with the five best runs (17 + 12).
  const int16_t plotTop = refY(29) + 1;
  const Rect plot = {refX(5), plotTop, int16_t(plotRight - refX(5)), int16_t(refY(105) - plotTop)};
  ok &= renderBestLine(gfx, s, plot.x, plot.right());
  const int separatorSpace = refX(12);
  GraphBars bars;
  if (!prepareGraphBars(s, plot.w, separatorSpace, bars)) {
    return fail("invalid graph run identifiers.") && false;
  }
  Str axis[5];
  uint8_t nAxis = 0;
  TextGroup labels(Style(10, 6, VAlign::Middle));
  const Rect axisCol = {int16_t(plot.right() + refX(2)), 0,
                        int16_t(refX(250) - plot.right() - refX(2)), 1};
  const int16_t labelH = refY(12);
  for (int i = 0; i <= 8; i++) {
    const int value = minBar + i * minor;
    const int16_t y = plot.bottom() - int16_t(int32_t(plot.h) * i / 8);
    if (value % major == 0) {  // major: solid 1 px, labelled
      gfx.drawFastHLine(plot.x, y, plot.w, kBlack);
      const int16_t top = y - labelH / 2;
      // A label that would reach into the footer is left out (bottom line).
      if (top + labelH <= bodyRect().bottom() + 1 && nAxis < 5) {
        axis[nAxis].add(long(value));
        labels.add({axisCol.x, top, axisCol.w, labelH}, axis[nAxis++], Align::Left);
      }
    } else {                   // minor: dotted 1 px
      for (int16_t x = plot.x; x < plot.right(); x += 2) gfx.drawPixel(x, y, kBlack);
    }
  }
  ok &= labels.render(gfx, "graph axis");

  const int barWidth = max((plot.w - (bars.olderCount ? separatorSpace : 0) - bars.count * 2) /
                               bars.count, 3);
  const int barPitch = barWidth + 2;
  const int separator = bars.olderCount ? separatorSpace : 0;
  const float scale = float(plot.h) / (maxBar - minBar);
  for (int i = 0; i < bars.count; i++) {
    const int barX = plot.x + i * barPitch + (i >= bars.olderCount ? separator : 0);
    int barHeight = int((bars.bars[i].value - minBar) * scale);
    barHeight = constrain(barHeight, 0, int(plot.h));
    gfx.fillRect(barX, plot.bottom() - barHeight, barWidth, barHeight, kBlack);
  }
  if (bars.olderCount > 0)
    gfx.fillRect(plot.x + bars.olderCount * barPitch + separator / 2, plot.y, 1, plot.h + 1,
                 kBlack);
  // Rank labels: small digit (cap 7) in a circle, 2 px white around it.
  GraphLabel rank[5];
  int rankCount = 0;
  bool placed = false;
  for (int16_t pad = 2; pad >= 1 && !placed; pad--) {
    const GFXfont* labelFont = pickFont(Family::Bold, refS(7), "12345");
    gfx.setFont(labelFont);
    placed = layoutGraphLabels(gfx, bars, plot, barWidth, barPitch, separator, rank, rankCount,
                               max<int16_t>(1, refS(pad)));
  }
  if (!placed) ok = fail("graph rank labels do not fit.");
  else
    for (int i = 0; i < rankCount; i++) drawGraphLabel(gfx, rank[i]);
  return drawFooter(gfx, s.footer) && ok;
}

}  // namespace ui

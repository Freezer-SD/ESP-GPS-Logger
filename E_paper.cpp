// E-paper screens of the ESP-GPS-Logger.
//
// This file only decides WHAT is on each screen: texts and values from the
// logger. HOW it is laid out (rows, columns, fonts per panel) is done by the
// ESPGPS_Display templates, so the same code serves every display type
// (2.13" BN/B74/B73/B72/B1 and 2.66" BN, see Display_select.h).
#include "E_paper.h"
#include "Definitions.h"
#include "Screen_def.h"
#include "fs_select.h"
#include <Preferences.h>
#include <stdarg.h>
// Board, sail and ESP-GPS logos, made at the native size of this panel
// resolution (LOGO_PX, ESP_LOGO_PX), so they are drawn without scaling.
#ifdef PANEL_RES_266
#include "Fonts/Logos_266.h"
#else
#include "Fonts/Logos_213.h"
#endif
static_assert(SD_LOGO_PX == LOGO_PX, "SD_LOGO_PX in E_paper.h must be equal to LOGO_PX in Fonts/Logos_*.h");

using ui::num;

#ifndef T5_E_PAPER
void Boot_screen(void){};
void Sleep_screen(int choice){};
void Update_screen(int screen){};
#else

char time_now[8];
char time_now_sec[12];
int16_t displayHeight;
int16_t displayWidth;
int update_time();
const char* gpsChip(int longname);
#ifdef TRACKSPEED
extern double track_speed[10];
extern uint8_t track_hour[10];
extern uint8_t track_minute[10];
#endif

// ---------------------------------------------------------------------------
// Helpers.
extern const char SW_version_base[];

namespace {

// Speed in the configured unit (calibration_speed: mm/s -> km/h or knots).
static bool gPreviewDemo = false;  // true while the web preview draws
static int8_t gPreviewPhase = -1;  // web preview: which of two alternating parameters (0/1)
ui::Value spd(double mmps, int8_t decimals = 2) { return num(mmps * calibration_speed, decimals); }

ui::SpeedParam param(const char* label, const ui::Value& value) {
  ui::SpeedParam p;
  p.label = label;
  p.value = value;
  return p;
}

const char* speedUnitText() {
  if ((int)(calibration_speed * 100000) == 194) return "speed in knots";  // 1.94384449 m/s to knots
  if ((int)(calibration_speed * 1000000) == 3600) return "speed in km/h";
  return "";
}

int batteryPercent() {
  float p = 100 * (1 - (VOLTAGE_100 - RTC_voltage_bat) / (VOLTAGE_100 - VOLTAGE_0));
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return int(p);
}

// Remaining log time in hours; the SD query is slow, so once a minute.
int logHoursLeft() {
  static int hours = -1;
  static uint32_t when = 0;
  if (hours < 0 || millis() - when > 60000) {
    hours = Logtime_left(Free_space()) / 60;
    when = millis();
  }
  return hours;
}

// Free storage in kB (footer_storage = 1); slow query, so once a minute.
unsigned long storageKbLeft() {
  static unsigned long kb = 0;
  static uint32_t when = 0;
  if (when == 0 || millis() - when > 60000) {
    kb = (unsigned long)Free_space();
    when = millis();
  }
  return kb;
}

// Time the boot screen stays after its (2.5 s) full refresh.
#ifndef BOOT_SCREEN_HOLD_MS
#define BOOT_SCREEN_HOLD_MS 4000
#endif

// Signal levels for the footer icons (0..3 bars).
int8_t gpsLevel(int sats) {
  if (sats < 5) return 0;    // no usable fix
  if (sats < 10) return 1;
  if (sats < 15) return 2;
  return 3;
}
int8_t wifiLevel(int rssi) {
  if (rssi >= -60) return 3;
  if (rssi >= -70) return 2;
  if (rssi >= -80) return 1;
  return 0;
}

// "Jan".."Dec" for month 1..12 (the date in the footer: mmm-dd).
const char* monthName(int m) {
  static const char* const k[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  return m >= 1 && m <= 12 ? k[m - 1] : "---";
}

// Info bar: time and date, WiFi or GPS with signal icon, log space, battery.
// rtc: time and date from the RTC memory (sleep and boot screens).
ui::Footer footer(bool rtc = false) {
  static char t[8], d[12], s[8], b[8];
  ui::Footer f;
  // The running clock (NTP or GPS) when it is set; otherwise, for the
  // sleep screens, the time stored at the end of the session (if any).
  if (!update_time()) {
    f.time = time_now;
    snprintf(d, sizeof(d), "%s-%02d", monthName(tmstruct.tm_mon + 1), tmstruct.tm_mday);
    f.date = d;
  } else if (rtc && RTC_year >= 2020) {
    snprintf(t, sizeof(t), "%02d:%02d", RTC_hour, RTC_min);
    snprintf(d, sizeof(d), "%s-%02d", monthName(RTC_month), RTC_day);
    f.time = t;
    f.date = d;
  }
  if (!rtc && Wifi_on) {  // WiFi signal instead of the GPS group
    if (SoftAP_connection) {
      f.wifi = "AP";
      f.wifiLevel = 3;
    } else {
      f.wifi = "";  // only the icon: its arcs show the signal (no dBm number)
      f.wifiLevel = wifiLevel(Wifi_rssi);
    }
  } else if (!rtc && ubxMessage.monVER.swVersion[0]) {
    f.gps = gpsChip(0);
    f.satellites = ubxMessage.navPvt.numSV;
    f.gpsLevel = gpsLevel(ubxMessage.navPvt.numSV);
  }
  if (sdOK || LITTLEFS_OK) {  // footer_storage: 0 = hours of logging left, 1 = free MB
    if (config.footer_storage == 1) {
      // Three digits: "999kB", "1.84MB", "29.3MB", "123MB", "1.84GB", "29.3GB", "128GB".
      const char* unit[3] = {"kB", "MB", "GB"};
      float v = storageKbLeft();
      uint8_t u = 0;
      while (v >= 999.5f && u < 2) v /= 1024.0f, u++;
      const int dec = u == 0 || v >= 99.95f ? 0 : v >= 9.995f ? 1 : 2;
      snprintf(s, sizeof(s), "%.*f%s", dec, v, unit[u]);
    } else {
      // Short, so the date still fits next to it (a 5 digit hour count of a
      // large SD card pushed it out): "98h", "98d", "23M", "2.8Y".
      const int h = logHoursLeft();
      if (h < 99) snprintf(s, sizeof(s), "%dh", h);
      else if (h < 99 * 24) snprintf(s, sizeof(s), "%dd", h / 24);
      else if (h < 2 * 8766) snprintf(s, sizeof(s), "%dM", int(h / 730.5f));  // below 24 months
      else snprintf(s, sizeof(s), "%.1fY", h / 8766.0f);                     // 365.25 days
    }
    f.storage = s;
  }
  if (config.footer_battery == 1) snprintf(b, sizeof(b), "%.1fV", RTC_voltage_bat + 0.04);  // footer_battery: 1 = volt
  else snprintf(b, sizeof(b), "%d%%", batteryPercent());                                      // 0 = percent
  f.battery = b;
  f.batteryLevel = batteryPercent();
  return f;
}

// Against ghosting: the whole screen moves 1 pixel every SHIFT_INTERVAL_S
// seconds, 0 -> SHIFT_RANGE -> 0 (2.13" pixels, scaled on other panels). The
// layout is SHIFT_RANGE pixels narrower, so that strip stays empty (left,
// right or split). When the cycle is back at 0 the next update is a full
// refresh, so every full-refresh period contains exactly one back-and-forth.
#ifndef SHIFT_RANGE
#define SHIFT_RANGE 6        // was 10; smaller empty strip at the edge
#endif
#ifndef SHIFT_INTERVAL_S
#define SHIFT_INTERVAL_S 10  // 2 x 6 x 10 s = full refresh every 120 s
#endif
// Returns true when a shift cycle has completed (time for a full refresh).
bool updateShift() {
  static uint32_t last = 0;
  static int8_t direction = 1;
  if (offset < 0 || offset > SHIFT_RANGE) offset = 0;  // RTC value after a reset
  if (last == 0) {
    last = millis();
    return false;
  }
  if (millis() - last < SHIFT_INTERVAL_S * 1000UL) return false;
  last += SHIFT_INTERVAL_S * 1000UL;
  if (millis() - last > SHIFT_INTERVAL_S * 1000UL) last = millis();  // long pause (e.g. WiFi search)
  const int old = offset;
  offset += direction;
  bool cycle = false;
  if (offset >= SHIFT_RANGE) { offset = SHIFT_RANGE; direction = -1; }
  if (offset <= 0) { offset = 0; direction = 1; cycle = true; }
  Serial.printf("[shift] t=%lus offset %d -> %d%s\n", (unsigned long)(millis() / 1000), old, offset,
                cycle ? " (cycle done, full refresh)" : "");
  return cycle;
}

// Paged drawing on the active display: draw(gfx) is called once per page.
// Set after the first full refresh since power-up / wake-up.
bool gFullRefreshDone = false;

template <typename F>
bool show(bool full, F draw) {
  bool ok = true;
  if (!gFullRefreshDone) full = true;  // the first screen after init is always full
  gFullRefreshDone = true;
  ui::setPanel(displayIs266() ? ui::panel266() : ui::panel213());
  // Shift the whole screen 0..SHIFT_RANGE (2.13") pixels against ghosting;
  // the layout is that much narrower so nothing is cut off.
  ui::setShift(offset, SHIFT_RANGE);
  if (full) Serial.printf("[epd] t=%lus full refresh, offset %d\n", (unsigned long)(millis() / 1000), offset);
  epdBegin(full);
  do {
    ok = draw(epd());
  } while (epdNextPage());
  displayWidth = epd().width();
  displayHeight = epd().height();
  // Stack check: log the lowest free stack seen so far (per draw call).
  static UBaseType_t minFree = ~UBaseType_t(0);
  const UBaseType_t free = uxTaskGetStackHighWaterMark(NULL);
  if (free < minFree) {
    minFree = free;
    Serial.printf("[epd] stack free %u bytes (%s)\n", (unsigned)free, pcTaskGetTaskName(NULL));
  }
  return ok;
}

// Status screen: title, four lines (emphasis = bold lines bit mask).
struct Status {
  ui::StatusScreen s;
  char line[4][40];
  explicit Status(const char* title, bool rtcFooter = false) {
    ui::setLogo(runtimeLogo, ESP_LOGO_PX);    // ESP-GPS logo of this panel (Fonts/Logos_*.h)
    s.title = title;
    s.version = SW_version_base;              // under the logo
    s.display = displayShort(displayType());  // top right corner
    s.footer = footer(rtcFooter);
    for (int i = 0; i < 4; i++) line[i][0] = '\0';
  }
  // printf into line i; bold sets the emphasis bit.
  void set(int i, bool bold, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(line[i], sizeof(line[i]), fmt, args);
    va_end(args);
    s.lines[i] = line[i];
    if (bold) s.emphasis |= 1 << i;
  }
  bool draw(Adafruit_GFX& g) { return ui::drawStatus(g, s); }
};

// Top 5 of a result list (speed already in the display unit).
struct Rank_best {
  double speed[5];
  uint8_t hour[5];
  uint8_t minutes[5];
};
Rank_best copyGps_timeToRank(const GPS_time& gps) {
  Rank_best r;
  for (int i = 0; i < 5; i++) {
    r.speed[i] = gps.display_speed[9 - i] * calibration_speed;
    r.hour[i] = gps.time_hour[9 - i];
    r.minutes[i] = gps.time_min[9 - i];
  }
  return r;
}
Rank_best copyGps_speedToRank(const GPS_speed& gps) {
  Rank_best r;
  for (int i = 0; i < 5; i++) {
    r.speed[i] = gps.display_speed[9 - i] * calibration_speed;
    r.hour[i] = gps.time_hour[9 - i];
    r.minutes[i] = gps.time_min[9 - i];
  }
  return r;
}
Rank_best copyAlfa_speedToRank(const Alfa_speed& gps) {
  Rank_best r;
  for (int i = 0; i < 5; i++) {
    r.speed[i] = gps.avg_speed[9 - i] * calibration_speed;
    r.hour[i] = gps.time_hour[9 - i];
    r.minutes[i] = gps.time_min[9 - i];
  }
  return r;
}

void fillRank(ui::RankEntry* out, const Rank_best& rb) {
  for (int i = 0; i < 5; i++) {
    out[i].speed = float(rb.speed[i]);
    out[i].hour = rb.hour[i];
    out[i].minute = rb.minutes[i];
  }
}

// ---------------------------------------------------------------------------
// Values of a speed parameter (Screen_def.h), in mm/s.
const GPS_time* timeOf(uint8_t p) {
  switch (p) {
    case P_1S: return &S1;
    case P_2S: return &S2;
    case P_10S: return &S10;
    case P_30MIN: return &S1800;
    case P_1H: return &S3600;
  }
  return nullptr;
}
const GPS_speed* distOf(uint8_t p) {
  switch (p) {
    case P_100M: return &M100;
    case P_250M: return &M250;
    case P_500M: return &M500;
    case P_NM: return &M1852;
  }
  return nullptr;
}
// Rank r (0 = best .. 9).
double pBest(uint8_t p, int r) {
  if (const GPS_time* t = timeOf(p)) return t->display_speed[9 - r];
  if (const GPS_speed* m = distOf(p)) return m->display_speed[9 - r];
  if (p == P_ALFA) return A500.avg_speed[9 - r];
#ifdef TRACKSPEED
  if (p == P_TRK) return track_speed[9 - r];
#endif
  return 0;
}
void pClock(uint8_t p, int r, uint8_t& hour, uint8_t& minute) {
  hour = minute = 0;
  if (const GPS_time* t = timeOf(p)) { hour = t->time_hour[9 - r]; minute = t->time_min[9 - r]; }
  else if (const GPS_speed* m = distOf(p)) { hour = m->time_hour[9 - r]; minute = m->time_min[9 - r]; }
  else if (p == P_ALFA) { hour = A500.time_hour[9 - r]; minute = A500.time_min[9 - r]; }
#ifdef TRACKSPEED
  else if (p == P_TRK) { hour = track_hour[9 - r]; minute = track_minute[9 - r]; }
#endif
}
// Ranks 1-5 (page 0) or 6-10 (page 1) in the display unit.
Rank_best pRank(uint8_t p, uint8_t page) {
  Rank_best r;
  for (int i = 0; i < 5; i++) {
    const int rank = i + (page ? 5 : 0);
    r.speed[i] = pBest(p, rank) * calibration_speed;
    pClock(p, rank, r.hour[i], r.minutes[i]);
  }
  return r;
}
// Last (or running) run.
double pLast(uint8_t p) {
  if (const GPS_time* t = timeOf(p)) return t->display_last_run;
  if (const GPS_speed* m = distOf(p)) return m->display_last_run;
  if (p == P_ALFA) return A500.alfa_speed_max;
  return 0;
}
// Average of the 5 best runs.
double pAvg5(uint8_t p) {
  if (const GPS_time* t = timeOf(p)) return t->avg_5runs;
  if (const GPS_speed* m = distOf(p)) return m->avg_5runs;
  if (p == P_ALFA) return A500.alfa_average;
  double sum = 0;
  for (int i = 0; i < 5; i++) sum += pBest(p, i);
  return sum / 5;
}
// Best of the session, updated during the run.
double pSession(uint8_t p) {
  if (const GPS_time* t = timeOf(p)) return t->display_max_speed;
  if (const GPS_speed* m = distOf(p)) return max(m->display_speed[9], m->m_max_speed);
  if (p == P_ALFA) return A500.display_max_speed;
  return pBest(p, 0);
}
// Value and label of one parameter of a large speed screen (part.variant or
// one of the other parameters). Labels: "10s max", "Alfa" (last Alfa),
// "Dist km" ...
ui::SpeedParam largeParam(uint8_t p, uint8_t v) {
  static char labels[MAX_SCREEN_PARAMS][16];
  static uint8_t next = 0;
  char* label = labels[next];
  next = (next + 1) % MAX_SCREEN_PARAMS;  // all parameters of a screen are in use at the same time
  if (v == V_DEFAULT) v = V_RUN;
  const int8_t dec = (p == P_1S || p == P_2S || p == P_10S) ? 1 : 2;
  snprintf(label, sizeof(labels[0]), "%s %s", paramName(p), variantName(v));
  const GPS_time* t = timeOf(p);
  const GPS_speed* m = distOf(p);
  if (t || m) {
    double x = 0;
    switch (v) {
      case V_ACT: x = t ? t->avg_s : m->m_speed; break;
      case V_RUN: x = pLast(p); break;
      case V_MAX: x = pSession(p); break;
      case V_AVG: x = pAvg5(p); break;
      case V_MIN: x = pBest(p, 4); break;
    }
    return param(label, spd(x, dec));
  }
  if (p == P_ALFA) {
    switch (v) {
      case V_ACT: return param(label, spd(A500.alfa_speed, 2));
      case V_RUN:  // the last Alfa, or MISS
        return param("Alfa", A500.alfa_speed_max * calibration_speed > 1 ? spd(A500.alfa_speed_max, 2)
                                                                        : ui::text("MISS"));
      case V_MAX: return param(label, spd(A500.display_max_speed, 2));
      case V_AVG: return param(label, spd(A500.alfa_average, 2));
      default: return param(label, spd(pBest(P_ALFA, 4), 2));
    }
  }
  if (p == P_TRK) {  // only results of complete tracks
    if (v == V_ACT || v == V_RUN) v = V_MAX;
    snprintf(label, sizeof(labels[0]), "Trk %s", variantName(v));
    return param(label, spd(v == V_MAX ? pBest(P_TRK, 0) : v == V_AVG ? pAvg5(P_TRK) : pBest(P_TRK, 4), 2));
  }
  switch (p) {
    case P_DIST: return param("Dist km", num(Ublox.total_distance / 1000000, 2));
    case P_RDIST: return param("Run m", num(Ublox.alfa_distance / 1000, 0));
    case P_GATE: return param("Gate", num(alfa_window, 0));
    case P_EXIT: return param("Exit", num(alfa_exit > 99 ? 99 : alfa_exit, 0));
    case P_TDIS: return param("Tdis m", num(startRes.afstandTotLijn, 0));
    case P_TTIME: return param("Time s", num(track_time, 0));
    case P_CLOCK: return param("", ui::text(time_now));
  }
  return ui::SpeedParam();
}

// Default parameter of the top 5 screens.
uint8_t defaultTop5Param(char code) {
  switch (code) {
    case '5': return P_ALFA;
    case '8': return P_500M;
    case 'A': return P_2S;
    case 'F': return P_100M;
    case 'G': return P_NM;
  }
  return P_10S;
}

bool top5(Adafruit_GFX& g, const char* label, const Rank_best& rb, uint8_t first = 1,
          const Rank_best* otherPage = nullptr, uint8_t otherFirst = 0) {
  ui::RankScreen s;
  s.label = label;
  s.firstRank = first;
  fillRank(s.entries, rb);
  static ui::RankEntry other[5];
  if (otherPage) {  // two pages (Track 1-5 / 6-10) with the same font
    fillRank(other, *otherPage);
    s.matchEntries = other;
    s.matchFirstRank = otherFirst;
  }
  s.footer = footer();
  return ui::drawRanking(g, s);
}

bool rows4(Adafruit_GFX& g, const char* l1, ui::Value v1, const char* l2, ui::Value v2,
           const char* l3, ui::Value v3, const char* l4, ui::Value v4) {
  ui::StatRows s;
  s.rows[0] = {l1, v1};
  s.rows[1] = {l2, v2};
  s.rows[2] = {l3, v3};
  s.rows[3] = {l4, v4};
  s.footer = footer();
  return ui::drawStatRows(g, s);
}

// 2 s last/best on top, three rows below (STATS1, STATSB).
bool twoSecond(Adafruit_GFX& g, const char* l1, ui::Value v1, const char* l2, ui::Value v2,
               const char* l3, ui::Value v3) {
  ui::TwoSecondScreen s;
  s.last = spd(S2.display_last_run, 1);
  s.best = spd(S2.display_speed[9]);
  s.rows[0] = {l1, v1};
  s.rows[1] = {l2, v2};
  s.rows[2] = {l3, v3};
  s.footer = footer();
  return ui::drawTwoSecond(g, s);
}

// Board and sail logos of the sleep screen (stored inverted and mirrored,
// as drawn by the former GxEPD driver).
ui::Bitmap logo(const uint8_t* data, uint16_t w, uint16_t h) {
  return ui::bitmap(data, w, h, ui::Bitmap::Inverted | ui::Bitmap::Mirrored);
}
ui::Bitmap boardLogo(int choice) {
  switch (choice) {
    case 21: return Logo1_geladen ? logo(Logo1, LOGO_PX, LOGO_PX) : ui::bitmap(nullptr, 1, 1);  // free logo from /Logo1.bin on the SD card (size of the panel logos)
    case 1: return logo(Starboard_logoS_zwart, LOGO_PX, LOGO_PX);
    case 2: return logo(Fanatic_logoS_zwart, LOGO_PX, LOGO_PX);
    case 3: return logo(JP_logoS_zwart, LOGO_PX, LOGO_PX);
    case 4: return logo(NoveNove_logoS_zwart, LOGO_PX, LOGO_PX);
    case 5: return logo(Mistral_logoS_zwart, LOGO_PX, LOGO_PX);
    case 6: return logo(Goya_logoS_zwart, LOGO_PX, LOGO_PX);
    case 7: return logo(Patrik_logoS_zwart, LOGO_PX, LOGO_PX);
    case 8: return logo(Severne_logoS_zwart, LOGO_PX, LOGO_PX);
    case 9: return logo(Tabou_logoS_zwart, LOGO_PX, LOGO_PX);
    case 10: return logo(F2_logo_zwart, LOGO_PX, LOGO_PX);
    case 11: return logo(epd_bitmap_Schwechater, LOGO_PX, LOGO_PX);
    case 12: return logo(Thommen1_logo_BW, LOGO_PX, LOGO_PX);
    case 13: return logo(BIC_logo_BW, LOGO_PX, LOGO_PX);
    case 14: return logo(Carbon_art, LOGO_PX, LOGO_PX);
    case 15: return logo(FutureFly_logo_zwart, LOGO_PX, LOGO_PX);
    case 16: return logo(OneHundred_logoS_zwart, LOGO_PX, LOGO_PX);
    case 17: return logo(FMX_logoS_zwart, LOGO_PX, LOGO_PX);
    case 18: return logo(Phantom_logoS_zwart, LOGO_PX, LOGO_PX);
    case 19: return logo(f4_foils_logoS_zwart, LOGO_PX, LOGO_PX);
    case 20: return logo(Logo_LISA, LOGO_PX, LOGO_PX);
    default: return ui::bitmap(nullptr, 1, 1);  // no logo
  }
}
ui::Bitmap sailLogo(int choice) {
  switch (choice) {
    case 17: return Logo2_geladen ? logo(Logo2, LOGO_PX, LOGO_PX) : ui::bitmap(nullptr, 1, 1);  // free logo from /Logo2.bin on the SD card (size of the panel logos)
    case 1: return logo(GAsails_logoS_zwart, LOGO_PX, LOGO_PX);
    case 2: return logo(DuoTone_logoS_zwart, LOGO_PX, LOGO_PX);
    case 3: return logo(NP_logoS_zwart, LOGO_PX, LOGO_PX);
    case 4: return logo(Pryde_logoS_zwart, LOGO_PX, LOGO_PX);
    case 5: return logo(Loftsails_logoS_zwart, LOGO_PX, LOGO_PX);
    case 6: return logo(Gunsails_logoS_zwart, LOGO_PX, LOGO_PX);
    case 7: return logo(Point7_logoS_zwart, LOGO_PX, LOGO_PX);
    case 8: return logo(Simmer_logoS_zwart, LOGO_PX, LOGO_PX);
    case 9: return logo(Naish_logoS_zwart, LOGO_PX, LOGO_PX);
    case 10: return logo(Severne_logoS_zwart, LOGO_PX, LOGO_PX);
    case 11: return logo(S2maui_logoS_zwart, LOGO_PX, LOGO_PX);
    case 12: return logo(North_Sails_logoS_zwart, LOGO_PX, LOGO_PX);
    case 13: return logo(Challenger_Sails_logoS_zwart, LOGO_PX, LOGO_PX);
    case 14: return logo(Phantom_logoS_zwart, LOGO_PX, LOGO_PX);
    case 15: return logo(Patrik_logoS_zwart, LOGO_PX, LOGO_PX);
    case 16: return logo(Logo_LISA_vertical, LOGO_PX, LOGO_PX);
    default: return ui::bitmap(nullptr, 1, 1);
  }
}

}  // namespace

// ---------------------------------------------------------------------------
// Time and GPS chip (also used by other screens).
int update_time() {
  if (!NTP_time_set) {
    if (!Gps_time_set) {
      if (Set_GPS_Time(config.timezone)) Gps_time_set = 1;
    }
  }
  if ((!Gps_time_set && !NTP_time_set) || !getLocalTime(&tmstruct)) return 1;
  sprintf(time_now, "%02d:%02d", tmstruct.tm_hour, tmstruct.tm_min);
  sprintf(time_now_sec, "%02d:%02d:%02d", tmstruct.tm_hour, tmstruct.tm_min, tmstruct.tm_sec);
  return 0;
}

const char* gpsChip(int longname) {
  switch (config.ublox_type) {
    case M8_9600BD: return longname ? "M8 9.6Kbd" : "M8";
    case M8_38400BD: return longname ? "M8 38.4Kbd" : "M8";
    case M8_115200BD: return longname ? "M8 115.2Kbd" : "M8";
    case M9_9600BD: return longname ? "M9 9.6Kbd" : "M9";
    case M9_38400BD: return longname ? "M9 38.4Kbd" : "M9";
    case M9_115200BD: return longname ? "M9 115.2Kbd" : "M9";
    case M10_9600BD: return longname ? "M10 9.6Kbd" : "M10";
    case M10_38400BD: return longname ? "M10 38.4Kbd" : "M10";
    case M10_115200BD: return longname ? "M10 115.2Kbd" : "M10";
    default: return "unknown";
  }
}

// ---------------------------------------------------------------------------
// Boot, off and sleep screens.
void Boot_screen(void) {
  ui::setPanel(displayIs266() ? ui::panel266() : ui::panel213());
  epdInit();
  gFullRefreshDone = false;
  if (RTC_voltage_bat < RTC_minimum_voltage_bat) {
    Status st("Sleeping", true);
    st.set(0, false, "Go back to sleep...");
    st.set(1, true, "Low voltage: %.2f V", RTC_voltage_bat);
    st.set(2, true, "Please charge LiPo!");
    st.set(3, false, "%s", RTC_Sleep_txt);
    show(true, [&](Adafruit_GFX& g) { return st.draw(g); });
  } else {
    Status st("Booting", true);
    st.s.footer.time = "";        // time and date are not known yet
    st.s.footer.date = nullptr;
    st.set(0, false, "%s", E_paper_version);
    if (sdOK) st.set(1, false, "SD: %d MB", freeSpace);
    else if (!LITTLEFS_OK) st.set(1, true, "No SD card");  // nothing can be logged
    if (LITTLEFS_OK) st.set(2, false, "Local: %d KB", (LITTLEFS.totalBytes() - LITTLEFS.usedBytes()) / 1024);
    show(true, [&](Adafruit_GFX& g) { return st.draw(g); });
    delay(BOOT_SCREEN_HOLD_MS);  // readable after the full refresh
  }
}

void Off_screen(int choice) {  // 0/1: saving or sleeping, 2: shutdown low battery
  const float session_time = (millis() - start_logging_millis) / 1000;
  Status st(choice == 2 ? "Shutdown" : "Saving");
  if (choice == 2) {
    st.set(0, true, "Shutdown LOW Bat");
    st.set(1, false, "Bat = %.2f V", RTC_voltage_bat);
  } else if (Shut_down_Save_session) {
    st.set(0, true, "Saving session");
    st.set(1, false, "Time: %.0f s", session_time);
    st.set(2, false, "AVG: %.2f", S10.avg_5runs * calibration_speed);
    st.set(3, false, "Dist: %.2f km", Ublox.total_distance / 1000000);
  } else {
    st.s.title = "Sleeping";
    st.set(0, true, "Going back to sleep");
  }
  show(false, [&](Adafruit_GFX& g) { return st.draw(g); });
}

// Four significant digits, so a value never gets wider than "12.34":
// 12.34, 123.4, 1234. The limits round like "%.*f" does (99.996 -> 100.0).
static ui::Value sig4(float v) {
  const float a = fabsf(v);
  return num(v, a >= 999.95f ? 0 : a >= 99.995f ? 1 : 2);
}

// Screen during deep sleep: 0 = short summary, 1..3 = Simon screens.
void Sleep_screen(int choice) {
  // The sleep screen stays for hours: one pixel further at every refresh.
  {
    const int old = offset;
    offset = (offset < 0 || offset >= SHIFT_RANGE) ? 0 : offset + 1;
    Serial.printf("[shift] sleep screen offset %d -> %d\n", old, offset);
  }
  ui::setPanel(displayIs266() ? ui::panel266() : ui::panel213());
  epdInit();
  gFullRefreshDone = false;
  if (choice == 0) {
    Status st("Sleep", true);
    st.set(0, true, "Dist: %.0f", RTC_distance);  // km, as Jan shows it
    st.set(1, true, "AVG: %.2f", RTC_avg_10s);
    st.set(2, true, "2s: %.2f", RTC_max_2s);
    show(true, [&](Adafruit_GFX& g) { return st.draw(g); });
    return;
  }
  ui::SleepScreen s;
  struct Row { const char* l1; float v1; const char* l2; float v2; };
  const Row simon1[6] = {{"AV:", RTC_avg_10s, "2sec:", RTC_max_2s}, {"R1:", RTC_R1_10s, "Dist:", RTC_distance},
                         {"R2:", RTC_R2_10s, "Alph:", RTC_alp}, {"R3:", RTC_R3_10s, "1h:", RTC_1h},
                         {"R4:", RTC_R4_10s, "NM:", RTC_mile}, {"R5:", RTC_R5_10s, "500m:", RTC_500m}};
  const Row simon2[6] = {{"100:", RTC_100m, "2s:", RTC_max_2s}, {"250:", RTC_250m, "10s:", RTC_R1_10s},
                         {"500:", RTC_500m, "AVG:", RTC_avg_10s}, {"NM:", RTC_mile, ".5h:", RTC_30m},
                         {"Alf:", RTC_alp, "1h:", RTC_1h}, {"Avg:", RTC_avg_alp, "Dis:", RTC_distance}};
  const Row simon3[6] = {{"AV:", RTC_avg_10s, "1s:", RTC_max_1s}, {"R1:", RTC_R1_10s, "2s:", RTC_max_2s},
                         {"R2:", RTC_R2_10s, "100m:", RTC_100m}, {"R3:", RTC_R3_10s, "250m:", RTC_250m},
                         {"NM:", RTC_mile, "500m:", RTC_500m}, {"DS:", RTC_distance, "Alph:", RTC_alp}};
  const Row* rows = choice == 2 ? simon2 : choice == 3 ? simon3 : simon1;
  for (int i = 0; i < 6; i++) s.rows[i] = {rows[i].l1, sig4(rows[i].v1), rows[i].l2, sig4(rows[i].v2)};
  s.id = RTC_Sleep_txt;
  s.idFont = &SF_Distant_Galaxy9pt7b;
  s.unit = speedUnitText();
  s.boardLogo = boardLogo(RTC_Board_Logo);
  s.sailLogo = sailLogo(RTC_Sail_Logo);
  s.footer = footer(true);
  show(true, [&](Adafruit_GFX& g) { return ui::drawSleep(g, s); });
}

// ---------------------------------------------------------------------------
// Speed screen.
namespace {

// Screen definitions being drawn (copies, set under drawLock()): the web
// preview draws other screens than the e-paper.
ScreenDef gStat, gSpeed;
SemaphoreHandle_t drawLock() {
  static SemaphoreHandle_t m = xSemaphoreCreateMutex();
  return m;
}

// Field actually shown (gSpeed.code, switched by the run situation).
int speedField() {
  int field = gSpeed.code;
  if (field == 'L') field = gSpeed.p1 == P_AUTO ? SPEED1 : 'L';  // large screen: automatic or its values
  const bool alfa_screen = (Ublox.alfa_distance / 1000 < 350) & (abs(alfa_window) < 100);
  // Alfa priority: on every screen while rotating (speed_screen_time), and on
  // screens with the letter a.
  if (alfa_screen && !gPreviewDemo && (config.speed_screen_time > 0 || (gSpeed.style & SS_ALFA))) return SPEED3;
  if (gSpeed.p1 != P_NONE && gSpeed.p1 != P_AUTO) return field;  // parameter chosen: no automatic switch
  const bool nautical_mile_screen = Ublox.alfa_distance / 1000 > 1852;
  const bool x_10km_screen =
      ((int)(Ublox.total_distance / 1000000) % 10 == 0) & (Ublox.alfa_distance / 1000 > 1000);
  if (field == SPEED1) {
    field = SPEED2;
    if (nautical_mile_screen) field = SPEED4;
    if (x_10km_screen) field = SPEED5;
    if (alfa_screen) field = SPEED3;
  }
  if (field == SPEED2) {
    field = SPEED2;
    if (nautical_mile_screen) field = SPEED4;
  }
  if (field == SPEED7) {
    field = SPEED7;
    if (alfa_screen) field = SPEED3;
  }
  if (field == SPEED8) {
    field = SPEED8;
    if (alfa_screen) field = SPEED3;
  }
  if (field == SPEED9) {
    field = SPEED2;
    if (nautical_mile_screen) field = SPEED4;
    if (Ublox.alfa_distance / 1000 < 1000) field = SPEED8;
    if (S10.s_max_speed > S10.display_speed[5]) field = SPEED2;
    if (alfa_screen) field = SPEED3;
  }
  return field;
}

// Progress bar in percent: run distance (or the hour) of the field.
int8_t speedProgress(int field) {
  static uint32_t start_hour_millis = millis();
  static int low_speed_seconds = 0;
  if (S10.avg_s > 2000) low_speed_seconds = 0;  // reset when the 10 s speed drops under 2 m/s for 120 s
  low_speed_seconds++;
  if (low_speed_seconds > 120) start_hour_millis = millis();
  const uint32_t log_seconds = (millis() - start_hour_millis) / 1000;
  double fraction;
  const uint8_t p = gSpeed.p1;
  if (p == P_1H || p == P_30MIN) {
    const uint32_t window = p == P_1H ? 3600 : 1800;
    if (log_seconds > window) start_hour_millis = millis();
    fraction = double(log_seconds) / window;
  } else if (distOf(p) || p == P_ALFA) {
    const double meters = p == P_100M ? 100 : p == P_250M ? 250 : p == P_500M || p == P_ALFA ? 500 : 1852;
    fraction = Ublox.alfa_distance / 1000.0 / meters;
  } else if (field == SPEED8) {
    if (log_seconds > 3600) start_hour_millis = millis();
    fraction = log_seconds / 3600.0;
  } else {
    const double meters = field == SPEED3 ? 250 : field == SPEED7 ? 500 : config.bar_length;
    fraction = Ublox.alfa_distance / 1000.0 / meters;
  }
  if (fraction > 1) fraction = 1;
  if (fraction < 0) fraction = 0;
  return int8_t(fraction * 100);
}

// Speed screens 2, 6, A and B with a parameter, e.g. 2(500m), 6(500m,NM).
bool fillParamSpeed(ui::SpeedScreen& s, int field) {
  const ScreenDef& d = gSpeed;
  if (d.p1 == P_NONE) return false;
  static char la[8], lb[8];
  const char* a = paramName(d.p1);
  snprintf(la, sizeof(la), "%s ", a);
  switch (field) {
    case SPEED2:  // run / average of the 5 best
      s.left = param(la, spd(pLast(d.p1), 1));
      s.right = param("Avg ", spd(pAvg5(d.p1), 1));
      s.param = param(a, spd(pLast(d.p1), 1));
      if (s.style == ui::SpeedStyle::Font1) s.layout = ui::SpeedLayout::Single;
      return true;
    case SPEED6: {  // two session bests side by side
      const uint8_t b = d.p2 != P_NONE ? d.p2 : P_10S;
      snprintf(lb, sizeof(lb), "%s ", paramName(b));
      s.left = param(la, spd(pSession(d.p1), 1));
      s.right = param(lb, spd(pSession(b), 1));
      s.param = param(a, spd(pSession(d.p1), 1));
      return true;
    }
    case SPEEDA:  // this run / session
    case SPEEDB:
      s.left = param(la, spd(pLast(d.p1), 1));
      s.right = param("TM ", spd(pSession(d.p1), 1));
      s.param = param(a, spd(pLast(d.p1), 1));
      if (field == SPEEDB) {
        static char detail[24];
        snprintf(detail, sizeof(detail), "Dist(m): %.0f", Ublox.total_distance / 1000);
        s.detail = detail;
        s.layout = ui::SpeedLayout::ParametersDetail;
      }
      return true;
  }
  return false;
}

// Large speed screen: very large speed, one corner parameter. Two parameters
// alternate every param_interval seconds; a new screen or situation (gate,
// Alfa result, NM ...) starts again with the first one.
void fillLargeSpeed(ui::SpeedScreen& s, int field) {
  const ScreenDef& d = gSpeed;
  s.tag = char(d.code);
  s.style = ui::SpeedStyle::Large;
  s.bar = speedBar(d, config.speed_large_font);
  s.speed = GPS_Signal_OK ? spd(gps_speed, 1) : ui::text("00.0");
  s.progress = speedProgress(field);
  if (gPreviewDemo) s.progress = 66;  // web preview: show that there is a bar
  ui::SpeedParam list[MAX_SCREEN_PARAMS];
  int count = 2;
  uint8_t situation = 0;
  auto pair = [&](uint8_t p1, uint8_t v1, uint8_t p2, uint8_t v2) {
    list[0] = largeParam(p1, v1);
    list[1] = largeParam(p2, v2);
  };
  if (d.p1 != P_NONE && field == d.code) {  // parameters of this screen
    const bool legacy = d.v1 == V_DEFAULT && d.p2 == P_NONE && paramIsSpeed(d.p1) &&
                        (field == SPEED2 || field == SPEED6 || field == SPEEDA || field == SPEEDB);
    const bool legacy6 = field == SPEED6 && d.v1 == V_DEFAULT && d.v2 == V_DEFAULT &&
                         d.p34[0] == P_NONE && paramIsSpeed(d.p1) && (d.p2 == P_NONE || paramIsSpeed(d.p2));
    if (legacy6) {  // 6(a,b): two session bests, as on font 0
      pair(d.p1, V_MAX, d.p2 != P_NONE ? d.p2 : P_10S, V_MAX);
    } else if (legacy && field == SPEED2) {  // 2(500m): this run / average, as on font 0
      pair(d.p1, V_RUN, d.p1, V_AVG);
    } else if (legacy && field != SPEED6) {  // A(x), B(x): this run / session
      pair(d.p1, V_RUN, d.p1, V_MAX);
    } else {  // the parameters in their order
      count = 0;
      for (int i = 0; i < MAX_SCREEN_PARAMS && paramAt(d, i) != P_NONE; i++)
        list[count++] = largeParam(paramAt(d, i), variantAt(d, i));
    }
  } else {
    switch (field) {
      case SPEED3:
        if ((abs(alfa_window) < 99) & (Ublox.alfa_distance / 1000 < 255)) {  // approach: gate / exit
          pair(P_GATE, 0, P_EXIT, 0);
          situation = 1;
        } else {  // result: last Alfa (or MISS) / session best
          pair(P_ALFA, V_RUN, P_ALFA, V_MAX);
          situation = 2;
        }
        break;
      case SPEED4: pair(P_NM, V_RUN, P_NM, V_MAX); break;
      case SPEED5: list[0] = largeParam(P_DIST, 0); count = 1; break;
      case SPEED6: pair(P_2S, V_MAX, P_10S, V_MAX); break;
      case SPEED7: pair(P_500M, V_RUN, P_500M, V_MAX); break;
      case SPEED8: pair(P_1H, V_ACT, P_1H, V_MAX); break;
      case SPEEDA:
      case SPEEDB: pair(P_2S, V_RUN, P_2S, V_MAX); break;
      case SPEEDC: count = 0; break;  // speed only
      case SPEEDD:
      case SPEEDE: list[0] = largeParam(P_CLOCK, 0); count = 1; break;
      case SPEEDF: pair(P_TDIS, 0, P_TTIME, 0); break;
      default: pair(P_10S, V_RUN, P_10S, V_AVG); break;  // 2: run / average
    }
  }
  // L(U...): automatic, the further values of the screen (e.g. the clock) alternate after it.
  if (d.code == 'L' && d.p1 == P_AUTO)
    for (int i = 1; i < MAX_SCREEN_PARAMS && paramAt(d, i) != P_NONE && count < MAX_SCREEN_PARAMS; i++)
      list[count++] = largeParam(paramAt(d, i), variantAt(d, i));
  // Large with t (time): the clock alternates as last value.
  if ((d.style & SS_SET) && (d.style & SS_TIME) && count < MAX_SCREEN_PARAMS) {
    bool has = false;
    for (int i = 0; i < count; i++) has |= list[i].value.text == time_now;
    if (!has) list[count++] = largeParam(P_CLOCK, 0);
  }
  // Which parameter now: they alternate every param_interval seconds; a new
  // screen or situation starts with the first one.
  int phase = 0;
  if (count > 1) {
    if (gPreviewDemo) {
      phase = gPreviewPhase > 0 ? gPreviewPhase % count : 0;
    } else {
      static uint32_t start = 0;
      static uint32_t lastKey = 0xFFFFFFFF;
      uint32_t key = uint32_t(field) | uint32_t(situation) << 8 | uint32_t(d.code) << 16;
      for (int i = 0; i < MAX_SCREEN_PARAMS; i++) key = key * 31 + paramAt(d, i) * 7 + variantAt(d, i);
      if (key != lastKey) {
        lastKey = key;
        start = millis();
      }
      if (config.param_interval > 0) phase = ((millis() - start) / (config.param_interval * 1000UL)) % count;
    }
  }
  if (count > 0) s.param = list[phase];
}

void fillSpeedScreen(ui::SpeedScreen& s, int field) {
  static char detail[24];
  if (speedLarge(gSpeed, config.speed_large_font)) {
    fillLargeSpeed(s, field);
    return;
  }
  s.tag = char(gSpeed.code);
  // Normal: font 0 with time, font 1 without (larger values); bar optional.
  s.style = speedClock(gSpeed, config.speed_large_font) ? ui::SpeedStyle::Font0 : ui::SpeedStyle::Font1;
  s.speed = GPS_Signal_OK ? spd(gps_speed, 1) : ui::text("00.0");
  s.time = time_now;
  s.progress = speedProgress(field);
  if (gPreviewDemo) s.progress = 66;  // web preview: show that there is a bar
  if (!speedBar(gSpeed, config.speed_large_font)) s.progress = -1;  // normal without bar
  // Font 0: two pairs; Font 1: one large value (Single) or two (Pair);
  // Font 2/3/4: one parameter (param).
  s.layout = ui::SpeedLayout::Parameters;
  if (fillParamSpeed(s, field)) return;
  switch (field) {
    case SPEED3:  // gate, alfa or MISS
      if ((abs(alfa_window) < 99) & (Ublox.alfa_distance / 1000 < 255)) {
        if (alfa_exit > 99) alfa_exit = 99;
        s.left = param("Gate", num(alfa_window, 0));
        s.right = param(" Ex ", num(alfa_exit, 0));
        s.param = param("Gate", num(alfa_window, 1));
        s.layout = s.style == ui::SpeedStyle::Font1 ? ui::SpeedLayout::Pair : ui::SpeedLayout::Parameters;
      } else if (A500.alfa_speed_max * calibration_speed > 1) {
        s.left = param("Alfa ", spd(A500.display_max_speed, 1));
        s.right = param("Ab ", spd(A500.alfa_speed_max, 1));
        s.param = param("Alfa", spd(A500.alfa_speed_max));
        if (s.style == ui::SpeedStyle::Font1) {
          s.left = param("Alfa ", spd(A500.alfa_speed_max));
          s.layout = ui::SpeedLayout::Single;
        }
      } else {
        s.left = param("Alfa MISS", ui::none());
        s.right = param("Ab ", spd(A500.alfa_speed_max, 1));
        s.param = param("Alfa", ui::text("MISS"));
        if (s.style == ui::SpeedStyle::Font1) s.layout = ui::SpeedLayout::Single;
      }
      break;
    case SPEED4:  // nautical mile
      s.left = param("NMa ", spd(M1852.display_speed[9], 1));
      s.right = param(" NM ", spd(M1852.m_max_speed, 1));
      s.param = param("NM", spd(M1852.m_max_speed));
      if (s.style == ui::SpeedStyle::Font1) {
        s.left = param("NM ", spd(M1852.m_max_speed));
        s.layout = ui::SpeedLayout::Single;
      }
      break;
    case SPEED5:  // distance
      s.left = param("Run", num(Ublox.total_distance / 1000, 0));
      s.right = param(" Dist", num(Ublox.alfa_distance / 1000000, 0));
      s.param = param("Dist", num(Ublox.total_distance / 1000000, 2));
      if (s.style == ui::SpeedStyle::Font1) {
        s.left = param("Dist ", num(Ublox.total_distance / 1000000, 2));
        s.layout = ui::SpeedLayout::Single;
      }
      break;
    case SPEED6:  // 2 s / 10 s
      s.left = param("2S ", spd(S2.display_max_speed, 1));
      s.right = param("10S ", spd(S10.display_max_speed, 1));
      s.param = param("10S", spd(S10.display_max_speed, 1));
      break;
    case SPEED7:  // 500 m
      s.left = param("500A", spd(M500.m_max_speed, 1));
      s.right = param("Max", spd(M500.display_speed[9], 1));
      s.param = param("500m", spd(M500.m_max_speed));
      if (s.style == ui::SpeedStyle::Font1) {
        s.left = param("500m ", spd(M500.m_max_speed));
        s.layout = ui::SpeedLayout::Single;
      }
      break;
    case SPEED8:  // 1 hour
      s.left = param("1hA ", spd(S3600.avg_s, 1));
      s.right = param("1hB ", spd(S3600.display_max_speed, 1));
      s.param = param("1h", spd(S3600.display_max_speed));
      if (s.style == ui::SpeedStyle::Font1) {
        s.left = param("1h ", spd(S3600.display_max_speed));
        s.layout = ui::SpeedLayout::Single;
      }
      break;
    case SPEEDA:  // current run max / session max (2 s)
    case SPEEDB:  // idem + distance
      s.left = param("CM ", spd(S2.display_last_run, 1));
      s.right = param("TM ", spd(S2.display_max_speed, 1));
      s.param = param("CM", spd(S2.display_last_run, 1));
      if (field == SPEEDB) {
        snprintf(detail, sizeof(detail), "Dist(m): %.0f", Ublox.total_distance / 1000);
        s.detail = detail;
        s.layout = ui::SpeedLayout::ParametersDetail;
      }
      break;
    case SPEEDC: s.layout = ui::SpeedLayout::SpeedOnly; break;
    case SPEEDD:
    case SPEEDE: s.layout = ui::SpeedLayout::TopProgress; break;
    case SPEEDF:  // track distance and time
      s.left = param("Tdis", num(startRes.afstandTotLijn, 0));
      s.right = param("Time", num(track_time, 0));
      s.param = param("Tdis", num(startRes.afstandTotLijn, 0));
      break;
    default:  // SPEED2: run / average
      s.left = param("Run", spd(S10.display_last_run, 1));
      s.right = param("Avg ", spd(S10.avg_5runs, 1));
      s.param = param("Run", spd(S10.display_last_run, 1));
      if (s.style == ui::SpeedStyle::Font1) {
        s.left = param("", spd(S10.display_last_run, 1));
        s.layout = ui::SpeedLayout::Single;
      }
      break;
  }
}

// ---------------------------------------------------------------------------
// Statistics screens.

// Bar graph of the runs (history per run in mm/s), top 5 numbered.
// thisRun: run number of each rank (time windows); nullptr: the label goes on
// the most recent bar with that speed (distances, Alfa).
bool graph(Adafruit_GFX& g, const uint16_t* history, uint8_t p, const int* thisRun, const char* title) {
  static float runs[NR_OF_BAR];
  ui::GraphScreen s;
  s.title = title;
  const int first = run_count >= NR_OF_BAR ? run_count - NR_OF_BAR + 1 : 0;
  const int n = run_count - first + 1;
  for (int i = 0; i < n; i++) runs[i] = history[(first + i) % NR_OF_BAR] * calibration_speed;
  if (gPreviewDemo && pBest(p, 0) <= 0) {  // web preview without data: reference runs
    const int cnt = 30;
    bool used[cnt] = {};
    for (int i = 0; i < cnt; i++) runs[i] = (14.0f + ((i * 7) % 9) * 1.3f) * 514.444f * calibration_speed;
    for (int r = 0; r < 5; r++) {
      int bi = -1;
      for (int i = 0; i < cnt; i++)
        if (!used[i] && (bi < 0 || runs[i] > runs[bi])) bi = i;
      used[bi] = true;
      s.best[r] = runs[bi];
      s.bestRun[r] = bi;
    }
    s.runs = runs;
    s.historyCount = NR_OF_BAR;
    s.runCount = cnt - 1;
    s.footer = footer();
    return ui::drawGraph(g, s);
  }
  for (int i = 0; i < 5; i++) {
    const double best = pBest(p, i);
    s.best[i] = best * calibration_speed;
    s.bestRun[i] = -1;
    if (best <= 0) continue;
    if (thisRun) {
      const int run = thisRun[9 - i] - first;
      if (run >= 0 && run < n) s.bestRun[i] = run;
    } else {
      for (int k = n - 1; k >= 0; k--) {
        bool taken = false;
        for (int j = 0; j < i; j++) taken |= s.bestRun[j] == k;
        if (!taken && fabs(history[(first + k) % NR_OF_BAR] - best) < 1.5) {
          s.bestRun[i] = k;
          break;
        }
      }
    }
  }
  for (int i = 0; i < 5; i++)  // labels must be unique
    for (int j = 0; j < i; j++)
      if (s.bestRun[i] == s.bestRun[j]) s.bestRun[i] = -1;
  s.runs = runs;
  s.historyCount = NR_OF_BAR;
  s.runCount = n - 1;
  s.footer = footer();
  return ui::drawGraph(g, s);
}

// History of a distance or Alfa (nullptr when not allocated).
uint16_t*& distHistory(uint8_t p) {
  static uint16_t* none = nullptr;
  switch (p) {
    case P_100M: return M100.speed_run;
    case P_250M: return M250.speed_run;
    case P_500M: return M500.speed_run;
    case P_NM: return M1852.speed_run;
    case P_ALFA: return A500.speed_run;
  }
  none = nullptr;
  return none;
}

// Allocates the history of the distance/Alfa graphs in the screen
// definitions, at most MAX_DISTANCE_GRAPHS; further ones show 10 s. A graph
// added later (web page) starts empty. Memory is never freed: at most 5 x 84 B.
void allocGraphHistory() {
  uint8_t used[MAX_DISTANCE_GRAPHS];
  uint8_t count = 0;
  ScreenDef* lists[2] = {statDefs, gpio12Defs};
  const int sizes[2] = {config.screen_count + 1, config.gpio12_count + 1};
  for (int l = 0; l < 2; l++) {
    for (int i = 0; i < sizes[l]; i++) {
      ScreenDef& d = lists[l][i];
      if (d.code != '7' || d.p1 < P_100M || d.p1 > P_ALFA) continue;
      bool known = false;
      for (uint8_t k = 0; k < count; k++) known |= used[k] == d.p1;
      if (!known) {
        if (count == MAX_DISTANCE_GRAPHS) {
          d.p1 = P_NONE;  // one too many: the normal 10 s graph
          continue;
        }
        used[count++] = d.p1;
      }
      uint16_t*& h = distHistory(d.p1);
      if (!h) h = (uint16_t*)calloc(NR_OF_BAR, sizeof(uint16_t));
      if (!h) d.p1 = P_NONE;
    }
  }
}

// Top 5 of a parameter; page 1 = ranks 6-10 (same font as page 0).
bool top5Param(Adafruit_GFX& g, uint8_t p, uint8_t page) {
  static char label[8];
  snprintf(label, sizeof(label), p == P_TRK ? "%s" : "%s ", paramName(p));
  const Rank_best mine = pRank(p, page), other = pRank(p, !page);
  return top5(g, label, mine, page ? 6 : 1, &other, page ? 1 : 6);
}

// Stat screens with a parameter or a second page (Screen_def.h).
bool drawParamStat(Adafruit_GFX& g, const ScreenDef& d, bool& done) {
  done = true;
  if (statTop5(d.code)) return top5Param(g, d.p1 != P_NONE ? d.p1 : defaultTop5Param(d.code), d.page);
  if (d.code == '4' && d.p1 != P_NONE) {
    static char title[12];
    snprintf(title, sizeof(title), "%s Avg:", paramName(d.p1));
    ui::RunsOverview s;
    s.title = title;
    s.average = spd(pAvg5(d.p1));
    for (int i = 0; i < 5; i++) s.runs[i] = spd(pBest(d.p1, i), 1);
    s.time = time_now;
    s.footer = footer();
    return ui::drawRunsOverview(g, s);
  }
  if (d.code == '7' && d.p1 != P_NONE) {
    static char title[32];
    if (const GPS_time* t = timeOf(d.p1)) {
      snprintf(title, sizeof(title), "Graph : Speed runs (%dsec)", t->time_window);
      return graph(g, t->speed_run, d.p1, t->this_run, title);
    }
    static uint16_t emptyHistory[NR_OF_BAR];
    const uint16_t* h = distHistory(d.p1);
    if (!h && gPreviewDemo) h = emptyHistory;  // preview of a graph not in the active config
    if (h) {
      snprintf(title, sizeof(title), "Graph : Speed runs (%s)", paramName(d.p1));
      return graph(g, h, d.p1, nullptr, title);
    }
  }
  done = false;
  return false;
}

bool drawStats(Adafruit_GFX& g, int screen) {
  if (gStat.code == screen && (gStat.p1 != P_NONE || gStat.page)) {
    bool done;
    const bool ok = drawParamStat(g, gStat, done);
    if (done) return ok;
  }
  switch (screen) {
    case STATS1:
      return twoSecond(g, "10sF: ", spd(S10.display_speed[9]), "10sS: ", spd(S10.display_speed[5]),
                       "AVG:  ", spd(S10.avg_5runs));
    case STATS2: {
      static int toggle = 0;
      toggle = !toggle;
      return rows4(g, "Dist: ", num(Ublox.total_distance / 1000000, 2), "1852m: ", spd(M1852.display_speed[9]),
                   toggle ? "1800s: " : "3600s: ",
                   spd(toggle ? S1800.display_max_speed : S3600.display_max_speed), "Alfa: ",
                   spd(A500.avg_speed[9]));
    }
    case STATS3:
      return rows4(g, "100m:", spd(M100.display_speed[9]), "250m:", spd(M250.display_speed[9]), "500m:",
                   spd(M500.display_speed[9]), "Alfa:", spd(A500.avg_speed[9]));
    case STATS4: {
      ui::RunsOverview s;
      s.average = spd(S10.avg_5runs);
      for (int i = 0; i < 5; i++) s.runs[i] = spd(S10.display_speed[9 - i], 1);
      s.time = time_now;
      s.footer = footer();
      return ui::drawRunsOverview(g, s);
    }
    case STATS5: return top5(g, "Alfa ", copyAlfa_speedToRank(A500));
    case STATS6: {  // Simon dashboard
      ui::DashboardScreen s;
      s.unit = speedUnitText();
      static const char* const left[6] = {"AV:", "R1:", "R2:", "R3:", "R4:", "R5:"};
      static const char* const right[6] = {"2sec:", "Prv :", "Dist:", "Alp :", "500m:", "NM:"};
      for (int i = 0; i < 6; i++) {
        s.leftLabels[i] = left[i];
        s.rightLabels[i] = right[i];
      }
      s.leftValues[0] = spd(S10.avg_5runs);
      for (int i = 0; i < 5; i++) {
        s.leftValues[i + 1] = spd(S10.display_speed[9 - i]);
        s.ranks[i] = S10.display_speed[9 - i] * calibration_speed;
      }
      s.rightValues[0] = spd(S2.display_speed[9]);
      s.rightValues[1] = spd(S10.display_last_run);  // previous run
      s.rightValues[2] = num(Ublox.total_distance / 1000000, 2);
      s.rightValues[3] = spd(A500.avg_speed[9]);
      s.rightValues[4] = spd(M500.display_speed[9]);
      s.rightValues[5] = spd(M1852.display_speed[9]);
      s.current = S10.s_max_speed * calibration_speed;  // line under the actual run
      s.footer = footer();
      return ui::drawDashboard(g, s);
    }
    case STATS7: return graph(g, S10.speed_run, P_10S, S10.this_run, "Graph : Speed runs (10sec)");
    case STATS8: return top5(g, "500m ", copyGps_speedToRank(M500));
    case STATS9: return top5(g, "10s ", copyGps_timeToRank(S10));
    case STATSA: return top5(g, "2s ", copyGps_timeToRank(S2));
    case STATSB:
      return twoSecond(g, "10sLast: ", spd(S10.display_last_run), "10sBest: ", spd(S10.display_speed[9]),
                       "AVG :  ", spd(S10.avg_5runs));
#ifdef TRACKSPEED
    case STATSC:
      return rows4(g, "P_dopp", spd(projected_doppler_track_speed), "Afstand", num(trajectAfstandMeters, 2),
                   "Doppler", spd(doppler_track_speed), "Speed", spd(gemiddeldeSnelheid_mmps));
    case STATSD:
    case STATSE: {
      Rank_best top, low;  // 1-5 and 6-10
      for (int i = 0; i < 5; i++) {
        top.speed[i] = track_speed[9 - i] * calibration_speed;
        top.hour[i] = track_hour[9 - i];
        top.minutes[i] = track_minute[9 - i];
        low.speed[i] = track_speed[4 - i] * calibration_speed;
        low.hour[i] = track_hour[4 - i];
        low.minutes[i] = track_minute[4 - i];
      }
      return screen == STATSD ? top5(g, "Trk", top, 1, &low, 6) : top5(g, "Trk", low, 6, &top, 1);
    }
#endif
    case STATSF: return top5(g, "100m ", copyGps_speedToRank(M100));
    case STATSG: return top5(g, "NM ", copyGps_speedToRank(M1852));
    case STATSH:
      return rows4(g, "100 last", spd(M100.display_last_run), "250 last", spd(M250.display_last_run),
                   "500 last", spd(M500.display_last_run), "Alfa last", spd(A500.alfa_speed_max));
    case STATSI:
      return rows4(g, "1s", spd(S1.display_speed[9]), "2s:", spd(S2.display_speed[9]), "10s:",
                   spd(S10.display_speed[9]), "Mile:", spd(M1852.avg_speed[9]));
    case STATSJ:
      return rows4(g, "1s last:", spd(S1.display_last_run), "2s last:", spd(S2.display_last_run),
                   "10s last:", spd(S10.display_last_run), "Mile last:", spd(M1852.display_last_run));
    case STATSK:
      return rows4(g, "Dist: ", num(Ublox.total_distance / 1000000, 2), "Avg 2s:", spd(S2.avg_5runs),
                   "Avg 10s:", spd(S10.avg_5runs), "Avg 500:", spd(M500.avg_5runs));
  }
  return false;
}

// ---------------------------------------------------------------------------
// Runtime status screens.
bool drawRuntime(Adafruit_GFX& g, int screen) {
  if (screen == BOOT_SCREEN) {
    Status st("Config");
    st.set(0, true, "Configuration");
    st.set(1, false, "%s", speedUnitText());
    return st.draw(g);
  }
  if (screen == GPS_INIT_SCREEN) {
    Status st("GPS init");
    if (config.ublox_type == 0xFF) {
      st.set(0, true, "Auto-detect GPS type");
    } else if (!ubxMessage.monVER.hwVersion[0]) {
      st.set(0, true, "GPS initializing");
      if (config.M10_high_nav == M10_HIGH_NAV_RATE) st.set(1, false, "M10 high-nav mode!");
      if (config.M10_high_nav == M10_DEFAULT_NAV) st.set(1, false, "M10 default nav mode");
    }
    return st.draw(g);
  }
  if (screen == WIFI_ON) {
    if (Wifi_on == 1) {
      const bool upload = isUploading || upload_OK || upload_file_rejected || !apiKeyValid || auto_upload_time_out;
      Status st(upload ? "GPS Data upload" : SoftAP_connection ? "Access point" : "Connected");
      int line = 0;
      if (isUploading) st.set(line++, true, "Uploading...");
      else if (upload_OK) st.set(line++, true, "Upload done");
      else if (upload_file_rejected) st.set(line++, true, "Error - File rejected!");
      else if (!apiKeyValid) st.set(line++, true, "Error - Invalid API key");
      else if (auto_upload_time_out) st.set(line++, true, uploadGeheugenFout ? "Error - No memory" : "Error - No connection");
      st.set(line++, !upload, "SSID: %s", SoftAP_connection ? "ESP32AP" : actual_ssid.c_str());
      if (SoftAP_connection) st.set(line++, false, "Password: password");
      st.set(line++, false, "http://%s", IP_adress.c_str());
      return st.draw(g);
    }
    if (ubxMessage.navPvt.numSV < 5) {
      Status st("Waiting");
      st.set(0, true, "Waiting for Sat >=5");
      st.set(1, false, "Please go outside...");
      return st.draw(g);
    }
    Status st("Ready");
    st.set(0, true, "Ready for action");
    if ((int)(calibration_speed * 100000) == 194)
      st.set(1, false, "Move faster than %.0f kn", config.start_logging_speed * 1.94384449);
    else
      st.set(1, false, "Move faster than %.0f km/h", config.start_logging_speed * 3.6);
    return st.draw(g);
  }
  if (screen == WIFI_STATION) {
    Status st("WiFi station");
    st.set(0, true, "Connecting to %s", actual_ssid.c_str());
    st.set(1, false, "AP: use magnet in %d s", wifi_search);
    if (T5_version == T5_VERSION_V2_3) st.set(2, false, "T5 V2.3");
    if (T5_version == T5_VERSION_V2_4) st.set(2, false, "T5 V2.4");
    return st.draw(g);
  }
  if (screen == WIFI_SOFT_AP) {
    Status st("Access point");
    st.set(0, true, "SSID: ESP32AP");
    st.set(1, false, "Password: password");
    st.set(2, false, "http://%s/", IP_adress.c_str());
    st.set(3, false, "Available in %d s", wifi_search);
    return st.draw(g);
  }
  if (screen == TROUBLE) {
    Status st("GPS trouble");
    st.set(0, true, "No GPS frames for");
    st.set(1, true, "more than 10 s....");
    return st.draw(g);
  }
  return false;
}

}  // namespace

// ---------------------------------------------------------------------------
// Called by the display task: draws the requested screen and waits.
void Update_screen(int screen) {
  static int count = 0, old_screen = -1;
  update_time();
  // Full refresh only once after power-up (in show) and after every shift
  // cycle; screen changes use a partial refresh.
  const bool full = updateShift();
  int update_delay = 100;
  if (screen == BOOT_SCREEN) update_delay = 1000;
  if (screen == SPEED) update_delay = 50;

  xSemaphoreTake(drawLock(), portMAX_DELAY);  // the web preview draws with the same code
  gStat = activeStat;
  gSpeed = activeSpeed;
  if (screen == SPEED) {
    ui::SpeedScreen s;
    fillSpeedScreen(s, speedField());
    show(full, [&](Adafruit_GFX& g) { return ui::drawSpeed(g, s); });
  } else if (screen >= STATS1) {
    show(full, [&](Adafruit_GFX& g) { return drawStats(g, screen); });
  } else {
    show(full, [&](Adafruit_GFX& g) { return drawRuntime(g, screen); });
  }
  xSemaphoreGive(drawLock());
  if (screen == BOOT_SCREEN) delay(1000);
  static uint32_t refresh_started = 0;
  const int refresh_time = millis() - refresh_started;
  if (screen >= STATS1) update_delay = config.Stat_screens_time * 1000 - refresh_time;
  if (update_delay < 100) update_delay = 100;
  old_screen = screen;
  count++;
  vTaskDelay(update_delay / portTICK_PERIOD_MS);
  refresh_started = millis();
}

#ifndef NO_WEB_SCREENS
// Web preview (Screens tab): draws one screen definition with the live data
// into a 1-bit BMP. Returns the malloc'd BMP (caller frees) or nullptr.
uint8_t* previewBmp(const ScreenDef& d, bool stat, int font, int phase, size_t& len) {
  if (xSemaphoreTake(drawLock(), pdMS_TO_TICKS(5000)) != pdTRUE) return nullptr;
  const ui::Panel& panel = displayIs266() ? ui::panel266() : ui::panel213();
  GFXcanvas1* c = new GFXcanvas1(panel.width, panel.height);
  uint8_t* bmp = nullptr;
  if (c && c->getBuffer()) {
    ui::setPanel(panel);
    ui::setShift(0, SHIFT_RANGE);
    c->fillScreen(1);
    update_time();
    const int oldFont = config.speed_large_font;
    gPreviewDemo = true;
    gPreviewPhase = phase;
    if (stat) {
      gStat = d;
      drawStats(*c, d.code);  // STATS1..STATSK are the characters '1'..'K'
    } else {
      gSpeed = d;
      if (font >= 0 && font <= 4) config.speed_large_font = font;
      ui::SpeedScreen s;
      fillSpeedScreen(s, speedField());
      ui::drawSpeed(*c, s);
    }
    config.speed_large_font = oldFont;
    gPreviewDemo = false;
    gPreviewPhase = -1;
    // BMP, 1 bit per pixel, rows top-down (negative height); bit 1 = white.
    const int w = panel.width, h = panel.height, src = (w + 7) / 8, row = ((w + 31) / 32) * 4;
    len = 62 + size_t(row) * h;
    bmp = (uint8_t*)calloc(1, len);
    if (bmp) {
      auto put32 = [&](int at, int32_t v) { for (int i = 0; i < 4; i++) bmp[at + i] = uint8_t(v >> (8 * i)); };
      bmp[0] = 'B'; bmp[1] = 'M';
      put32(2, len); put32(10, 62); put32(14, 40); put32(18, w); put32(22, -h);
      bmp[26] = 1; bmp[28] = 1; put32(34, row * h); put32(46, 2);
      bmp[58] = bmp[59] = bmp[60] = 255;  // palette: 0 black, 1 white
      for (int y = 0; y < h; y++) memcpy(bmp + 62 + y * row, c->getBuffer() + y * src, src);
    }
  }
  delete c;
  xSemaphoreGive(drawLock());
  return bmp;
}

#endif  // NO_WEB_SCREENS
#endif

// Screen_def.h
void enableGraphHistory() { allocGraphHistory(); }

#ifndef SCREEN_DEF_H
#define SCREEN_DEF_H
#include <stdint.h>

// Screen definitions in config.txt (stat_screen, speed_screen, gpio12_screen).
//
// Every character is a screen, as before. New, all optional:
//   - a parameter between brackets after the character: 9(500m), 6(500m,NM)
//   - a lowercase 'd' after it: a second page with ranks 6-10 (top 5 screens)
// Example: "69(Alfa)d7(2s)" = dashboard, top 5 Alfa, ranks 6-10 Alfa,
// graph of the 2 s runs. Without brackets every screen shows what it always
// showed, so existing configurations keep working.
//
// Large speed screen: L, then the letters b, t, a and the values, e.g.
// Lba(2rXm). The values decide what is shown (U = automatic like screen 1).
// Speed screens: style letters right after the screen (or after the brackets),
// the template of the screen:
//   l = large (otherwise normal), b = progress bar, t = time (normal only:
//   with t font 0, without t font 1 with larger values; on a large screen t
//   adds the clock as last alternating value), n = normal without bar/time.
//   Font 0 = bt, font 1 = b, large with bar = lb.
//   Without l, b, t or n speed_large_font decides (0 = bt, 1 = b, 2 = l, 4 = lb).
//   Further
//   a = Alfa priority: after a jibe this screen shows gate/exit and the Alfa
//       result, like the automatic screens 1, 7, 8 and 9 (with
//       speed_screen_time > 0 Alfa always has priority).
//   Without letters speed_large_font decides (0/1 normal, 2/3 large, 4 + bar).
// Parameters, compact: one character per part, optionally followed by a
// lowercase variant; two parameters alternate every param_interval s.
//   parts:    1 = 1 s, 2 = 2 s, X = 10 s, T = 30 min, H = 1 h,
//             C = 100 m, Q = 250 m, D = 500 m, N = NM, A = Alfa, K = track,
//             S = distance (km), R = run distance (m), G = gate, E = exit,
//             L = track distance to the line, P = track time, O = clock,
//             U = automatic (as screen 1; combine only with t)
//   variants: c = current, r = this run (default), m = session max,
//             a = average of the top 5, l = 5th of the top 5
//   Up to 4 parameters, they alternate in this order: 6l(2X DN) = 2 s,
//   10 s, 500 m, NM (spaces are allowed and ignored).
//   Example: "1b 6l(2rXm) 7b(DrDa) 2b(TmO)"
// The long form is still read: 6(2s.run,10s.max)lb, 9(500m)d.
// Normal screens (font 0/1) are unchanged: brackets only for 2, 6, A and B.

// Speed parameters ("onderdelen").
enum ScreenParam : uint8_t {
  P_NONE = 0,  // the screen's own default
  P_1S, P_2S, P_10S, P_30MIN, P_1H,  // time windows
  P_100M, P_250M, P_500M, P_NM,      // distances
  P_ALFA,                            // Alfa 500
  P_TRK,                             // 500 m track (start/finish line)
  // Large speed screens only (no speed parts):
  P_DIST,    // total distance (km)
  P_RDIST,   // distance of this run (m)
  P_GATE,    // Alfa gate distance
  P_EXIT,    // Alfa exit
  P_TDIS,    // track: distance to the line
  P_TTIME,   // track: time
  P_CLOCK,   // clock
  P_AUTO,    // automatic like screen 1: 10 s run/avg, NM after 1852 m, distance every 10 km
  P_COUNT
};

#define MAX_SCREEN_PARAMS 4  // alternating parameters of a large speed screen

// Variant of a speed part (large speed screens).
enum ParamVariant : uint8_t { V_DEFAULT = 0, V_ACT, V_RUN, V_MAX, V_AVG, V_MIN, V_COUNT };

// Speed screen style letters (ScreenDef::style).
enum SpeedStyleBits : uint8_t {
  SS_LARGE = 1,   // l: large speed, one corner parameter
  SS_BAR = 2,     // b: progress bar
  SS_ALFA = 4,    // a: Alfa (gate, result) has priority on this screen
  SS_TIME = 8,    // t: clock (normal: font 0, without: font 1 with larger values)
  SS_SET = 0x80,  // letters given; otherwise speed_large_font decides
};

struct ScreenDef {
  char code = '1';   // screen character as before ('1'-'9', 'A'-'M')
  uint8_t p1 = P_NONE;
  uint8_t p2 = P_NONE;
  uint8_t v1 = V_DEFAULT;  // variants of p1 / p2 (large speed screens)
  uint8_t v2 = V_DEFAULT;
  uint8_t p34[2] = {P_NONE, P_NONE};          // large speed screens: 3rd and 4th
  uint8_t v34[2] = {V_DEFAULT, V_DEFAULT};    // alternating parameter
  uint8_t page = 0;  // 0: ranks 1-5, 1: ranks 6-10
  uint8_t style = 0; // speed screens: SpeedStyleBits
};

#define MAX_STAT_DEFS 32
#define MAX_SPEED_DEFS 16

// Parses a definition; returns the number of screens (at least 1: an empty or
// unreadable string gives the screen in fallback). Parameters a screen does
// not support fall back to that screen's default, so a typo never gives an
// empty screen.
// largeFont: speed_large_font, decides the style of speed screens without
// letters (and so which parameters they accept).
uint8_t parseScreens(const char* text, ScreenDef* out, uint8_t max, bool stat, char fallback,
                     int largeFont = 0);

const char* paramName(uint8_t p);           // "500m", "NM", ... ("" for P_NONE)
bool paramIsTime(uint8_t p);                // 1s .. 1h
bool paramIsSpeed(uint8_t p);               // 1s .. Trk (has variants)
const char* variantName(uint8_t v);         // "act", "run", ... ("" for V_DEFAULT)
// Style of a speed screen: large / bar from its letters or speed_large_font.
bool speedLarge(const ScreenDef& d, int largeFont);
// Parameter i (0..MAX_SCREEN_PARAMS-1) of a screen and its variant.
uint8_t paramAt(const ScreenDef& d, int i);
uint8_t variantAt(const ScreenDef& d, int i);
bool speedBar(const ScreenDef& d, int largeFont);
bool speedClock(const ScreenDef& d, int largeFont);  // normal screens: font 0 (true) or 1
bool statTop5(char code);                   // top 5 screens (support 'd')

// Graphs of distances and Alfa need a per-run history, at most this many
// (about 84 bytes each). Further ones fall back to the 10 s graph.
#define MAX_DISTANCE_GRAPHS 3
// Allocates the history for the graphs in statDefs / gpio12Defs (E_paper.cpp).
void enableGraphHistory();

extern ScreenDef statDefs[MAX_STAT_DEFS];
extern ScreenDef gpio12Defs[MAX_STAT_DEFS];
extern ScreenDef speedDefs[MAX_SPEED_DEFS];
extern ScreenDef activeStat;   // stat screen being drawn
extern ScreenDef activeSpeed;  // speed screen selected (magnet/button)

#endif

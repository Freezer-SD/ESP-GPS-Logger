#pragma once
// ESPGPS_Display - content definitions.
//
// These structs describe *what* a screen shows. They contain no coordinates,
// font choices or panel checks: the templates (ui_templates.h) decide how the
// content is laid out on the active panel. A screen definition fills one of
// these structs and passes it to the matching template.

#include "ui_core.h"

namespace ui {

// ---------------------------------------------------------------------------
// Monochrome bitmap (rows MSB first, byte aligned) of any size. Templates
// scale it to fit their logo area, keeping the aspect ratio.
struct Bitmap {
  enum Flags : uint8_t { Inverted = 1, Mirrored = 2 };  // 0 bits are ink / flipped left-right
  const uint8_t* data;
  uint16_t width, height;
  uint8_t flags;
};
inline Bitmap bitmap(const uint8_t* data, uint16_t w, uint16_t h, uint8_t flags = 0) {
  Bitmap b;
  b.data = data;
  b.width = w;
  b.height = h;
  b.flags = flags;
  return b;
}

// ---------------------------------------------------------------------------
// Shared footer (info bar): time/date, GPS, storage and battery.
struct Footer {
  const char* time = "";           // "20:27"
  const char* date = nullptr;      // "Nov-16"; shown only without GPS/WiFi group and if it fits
  const char* gps = nullptr;       // GPS chip, e.g. "M10"; nullptr hides the GPS group
  int8_t satellites = -1;          // shown with the GPS chip
  int8_t gpsLevel = 0;             // 0..3 signal bars next to the satellite symbol
  const char* wifi = nullptr;      // WiFi signal text, e.g. "-67"; replaces the GPS group
  int8_t wifiLevel = 0;            // 0..3 arcs of the WiFi symbol
  const char* storage = nullptr;   // remaining log space, e.g. "24h"; nullptr hides it
  const char* battery = "";        // "3.9V"
  int8_t batteryLevel = 100;       // 0..100 %, fills the battery icon
};

// ---------------------------------------------------------------------------
// Runtime / status screens (boot, WiFi, GPS init, saving, sleep text ...).
struct StatusScreen {
  const char* title = "";          // shown in the header next to "ESP-GPS"
  const char* lines[4] = {};       // up to four text lines; nullptr = empty
  uint8_t emphasis = 0;            // bit i set: line i in bold
  const char* version = "";        // firmware version under the logo
  const char* display = "";        // display type, top right corner next to the logo
  Footer footer;
};

// Sleep summary: six rows of two label/value pairs, logos, ID.
struct SleepRow {
  const char* label1;
  Value value1;
  const char* label2;
  Value value2;
};
struct SleepScreen {
  SleepRow rows[6];
  const char* id = "";             // owner text, e.g. "Your ID"
  const GFXfont* idFont = nullptr; // optional fixed font for the ID (not scaled)
  const char* unit = "";           // vertical unit text, e.g. "speed in km/h"
  Bitmap boardLogo = {nullptr, 0, 0, 0};  // nullptr: default logo, width 0 + data: none
  Bitmap sailLogo = {nullptr, 0, 0, 0};
  bool showLogos = true;
  Footer footer;
};

// ---------------------------------------------------------------------------
// Speed screens. One SpeedScreen describes the selected field for the chosen
// font style; the template picks fonts and positions for the panel.
enum class SpeedStyle : uint8_t {
  Font0,  // two label/value pairs above the speed, progress bar and time
  Font1,  // larger parameter values, thin progress bar above the speed
  Large   // very large speed, one small parameter (value + label) top right;
          // optional progress bar along the top (`bar`), which lowers the
          // speed. Replaces the old fonts 2, 3 and 4.
};

enum class SpeedLayout : uint8_t {
  Parameters,        // left and right label/value pair
  ParametersDetail,  // as Parameters, with a detail line instead of the bar
  Single,            // one label/value pair (Font1: large single value)
  Pair,              // Font1: two equal values (Gate/Ex, 2S/10S, CM/TM)
  SpeedOnly,         // just the speed
  TopProgress        // speed with a progress bar along the top
};

struct SpeedParam {
  const char* label = "";
  Value value;
};

struct SpeedScreen {
  char tag = ' ';                  // screen id shown bottom right ('2'..'F')
  SpeedStyle style = SpeedStyle::Font0;
  SpeedLayout layout = SpeedLayout::Parameters;
  Value speed;                     // current speed, normally 1 decimal
  SpeedParam left, right;          // Font0/Font1: left and right parameter
  SpeedParam param;                // Large: the corner parameter (empty: none)
  bool bar = false;                // Large: progress bar along the top
  int8_t progress = -1;            // 0..100, -1 = no bar
  const char* time = nullptr;      // clock shown on Font0 / top-progress screens
  const char* detail = nullptr;    // ParametersDetail line, e.g. "Dist(m): 42320"
};

// ---------------------------------------------------------------------------
// Statistics screens.

// Label/value rows, font chosen as large as fits (stats 2, 3, C, H, I, J, K).
struct StatLine {
  const char* label;
  Value value;
};
struct StatRows {
  StatLine rows[4];
  uint8_t count = 4;
  Footer footer;
};

// Ranking of five results (stats 5, 8, 9, A, D, E, F, G).
struct RankEntry {
  float speed;
  uint8_t hour, minute;
};
struct RankScreen {
  const char* label = "";          // "10s ", "Alfa ", "Track" ...
  uint8_t firstRank = 1;           // 1 for Top 1-5, 6 for 6-10
  RankEntry entries[5];
  // Optional second page that must use the same font (Track 1-5 / 6-10).
  const RankEntry* matchEntries = nullptr;
  uint8_t matchFirstRank = 0;
  Footer footer;
};

// Two 2-second values on the first row and three label/value rows (stats 1, B).
struct TwoSecondScreen {
  const char* lastLabel = "2l:";
  Value last;
  const char* bestLabel = "2s:";
  Value best;
  StatLine rows[3];
  Footer footer;
};

// 10 s average with the five best runs and a clock (stats 4).
struct RunsOverview {
  const char* title = "10s Avg:";
  Value average;
  Value runs[5];
  const char* time = "";
  Footer footer;
};

// Six rows, two label/value columns, with a marker under the current rank
// (stats 6).
struct DashboardScreen {
  const char* leftLabels[6];
  Value leftValues[6];
  const char* rightLabels[6];
  Value rightValues[6];
  float current = 0;               // current run, marker below the matching rank
  float ranks[5];                  // left values 1..5 used to place the marker
  const char* unit = "";           // vertical unit text on the right, e.g. "speed in km/h"
  Footer footer;
};

// Bar graph of runs with the five best marked (stats 7).
struct GraphScreen {
  const char* title = "";
  float best[5];
  int bestRun[5];                  // run index of each best (-1: none)
  const float* runs = nullptr;     // history, runs[0..runCount]
  int historyCount = 0;
  int runCount = 0;
  Footer footer;
};

}  // namespace ui

#pragma once
// ESPGPS_Display - templates.
//
// Each template draws one family of screens. The layouts are written in rows
// and columns on the 2.13" reference panel and scaled to the active panel;
// fonts are picked per panel. Templates return false (and print an ERROR
// line) when the content does not fit, so a screen definition can be
// validated off-screen before it reaches the display. Templates clear the
// screen first unless stated otherwise.

#include "ui_content.h"
#include "ui_panel.h"

namespace ui {

// Building blocks (do not clear the screen).
bool drawFooter(Adafruit_GFX& gfx, const Footer& footer);
void drawScreenTag(Adafruit_GFX& gfx, char tag);

// Runtime family.
bool drawStatus(Adafruit_GFX& gfx, const StatusScreen& screen);
bool drawSleep(Adafruit_GFX& gfx, const SleepScreen& screen);

// Speed family (all fonts / layouts).
bool drawSpeed(Adafruit_GFX& gfx, const SpeedScreen& screen);

// Statistics family.
bool drawStatRows(Adafruit_GFX& gfx, const StatRows& screen);
bool drawRanking(Adafruit_GFX& gfx, const RankScreen& screen);
bool drawTwoSecond(Adafruit_GFX& gfx, const TwoSecondScreen& screen);
bool drawRunsOverview(Adafruit_GFX& gfx, const RunsOverview& screen);
bool drawDashboard(Adafruit_GFX& gfx, const DashboardScreen& screen);
bool drawGraph(Adafruit_GFX& gfx, const GraphScreen& screen);

// Clears the screen to white with black text, no wrapping.
void beginScreen(Adafruit_GFX& gfx);

}  // namespace ui

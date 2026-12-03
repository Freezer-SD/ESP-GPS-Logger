#pragma once
// ESPGPS_Display - screen templates for ESP-GPS-Logger e-paper panels.
//
//   ui::setPanel(ui::panel266());          // once, at start-up
//   ui::SpeedScreen s; s.speed = ui::num(36.8, 1); ...
//   ui::drawSpeed(display, s);             // any Adafruit_GFX target
//
// Content structs live in ui_content.h, templates in ui_templates.h and the
// panel profiles (all pixel positions and fonts) in panel_213.cpp/panel_266.cpp.
#include "ui_core.h"
#include "ui_content.h"
#include "ui_panel.h"
#include "ui_templates.h"
#include "ui_layout.h"
#include "ui_assets.h"

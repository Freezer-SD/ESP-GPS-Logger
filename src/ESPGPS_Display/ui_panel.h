#pragma once
// ESPGPS_Display - panel profiles.
//
// All screens are designed once, in rows and columns on the 2.13" panel
// (250 x 122, the reference). Other panels scale those proportions to their
// own resolution and pick, per text, the largest font that fits. A panel
// profile therefore only holds its name, its resolution and the fonts it
// adds to the shared font set:
//
//   ui::setPanel(ui::panel213());   or   ui::setPanel(ui::panel266());
//
// Only the profile that the firmware selects (and its fonts) is linked.

#include "ui_core.h"

namespace ui {

// Font families. Within a family the templates pick a size automatically.
enum class Family : uint8_t {
  Bold,     // FreeSans Bold; includes digit-only and capital-only cuts
  Regular,  // FreeSans (status lines)
  Mono,     // FreeMono Bold (dashboard labels)
  Wide      // DejaVu Sans Bold digits (speed under the parameters, decimals)
};

struct FontEntry {
  const GFXfont* font;
  Family family;
};

// A list of fonts; generated from extras/fontgen/fonts.spec (font_sets.cpp).
struct FontSet {
  const FontEntry* fonts;
  uint16_t count;
};

struct Panel {
  const char* name;
  int16_t width, height;          // landscape (rotation 1)
  const FontSet* extraFonts;      // fonts on top of the shared (2.13") set, or nullptr
};

const Panel& panel213();  // reference
const Panel& panel266();

void setPanel(const Panel& panel);
// The selected panel; only valid after setPanel().
const Panel& panel();
// Checks that a panel is selected and that the target matches it. Every
// template calls this first.
bool checkTarget(Adafruit_GFX& gfx);

}  // namespace ui

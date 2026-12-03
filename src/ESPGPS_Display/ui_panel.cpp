#include "ui_panel.h"

namespace ui {
namespace {
const Panel* gPanel = nullptr;
}

void setPanel(const Panel& p) { gPanel = &p; }

const Panel& panel() {
  static const Panel kNone = {"none", 0, 0, nullptr};
  return gPanel ? *gPanel : kNone;
}

bool checkTarget(Adafruit_GFX& gfx) {
  if (!gPanel) return fail("no panel selected, call ui::setPanel() first.");
  if (gfx.width() == gPanel->width && gfx.height() == gPanel->height) return true;
  return failf("display is %dx%d, panel %s expects %dx%d.", gfx.width(), gfx.height(),
               gPanel->name, gPanel->width, gPanel->height);
}

}  // namespace ui

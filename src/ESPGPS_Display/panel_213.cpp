// LilyGo T5 2.13" (250 x 122): the reference panel.
#include "ui_panel.h"
#include "ui_font_sets.h"

namespace ui {
namespace {
const Panel kPanel = {"2.13", 250, 122, &fontsets::k213};
}
const Panel& panel213() { return kPanel; }
}  // namespace ui

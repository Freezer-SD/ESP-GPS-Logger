// LilyGo T5 2.13" (250 x 122): the reference panel. Uses the shared fonts only.
#include "ui_panel.h"

namespace ui {
namespace {
const Panel kPanel = {"2.13", 250, 122, nullptr};
}
const Panel& panel213() { return kPanel; }
}  // namespace ui

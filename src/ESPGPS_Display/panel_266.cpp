// LilyGo T5 2.66" (296 x 152): the 2.13" design scaled by about 1.18. Its
// extra font sizes are listed in extras/fontgen/fonts.spec (set "266").
#include "ui_panel.h"
#include "ui_font_sets.h"

namespace ui {
namespace {
const Panel kPanel = {"2.66", 296, 152, &fontsets::k266};
}
const Panel& panel266() { return kPanel; }
}  // namespace ui

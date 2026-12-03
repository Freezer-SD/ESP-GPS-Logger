# GxEPD2 (partial copy)

Copy of GxEPD2 1.6.9 by Jean-Marc Zingg (GPL-3.0, see LICENSE): only the
files for the panels this firmware supports.

Why: Arduino links every .cpp file of a library. The unused drivers cost
about 79 kB of flash together.

Changes:
- three `#include <...>` changed to `#include "..."` (GxEPD2_GFX.h and
  GxEPD2_EPD.h), so the installed library is not used;
- each driver in epd/*.cpp is wrapped in `#if DISPLAY_HAS(...)` (see
  Display_select.h in the sketch folder), so a bin only contains the drivers
  of its panel resolution (PANEL_RES_213 / PANEL_RES_266 / SINGLE_PANEL in
  Definitions.h).

Adding a panel: copy epd/GxEPD2_xxx.h and .cpp from the library to epd/, wrap
the .cpp in the same `#if`, and add the type in Display_select.h/.cpp.

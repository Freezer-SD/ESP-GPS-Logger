# ESPGPS_Display

> **This copy** lives in `src/ESPGPS_Display` of the firmware and is compiled
> with it (no separate library needed). License: MIT, see `LICENSE`; fonts
> and GxEPD2: see `NOTICE`. The PC renderer and the `ScreenGallery` example
> belong to the standalone ESPGPS_Display library and are not part of this
> repository.

Screen templates for the ESP-GPS-Logger on e-paper: the LilyGo T5 2.13"
(250×122) as the reference, and the T5 2.66" (296×152) and future panels
derived from it.

Three layers, strictly separated:

| Layer | What | Where |
|---|---|---|
| **Content** | what a screen shows: texts and values, no coordinates or fonts | `ui_content.h` + your own screen definitions |
| **Templates** | the layout in rows and columns, designed once on the 2.13" | `tpl_runtime.cpp`, `tpl_speed.cpp`, `tpl_stats.cpp` |
| **Panel** | only name, resolution and any extra font sizes | `panel_213.cpp`, `panel_266.cpp` |

```cpp
#include "src/ESPGPS_Display/ESPGPS_Display.h"

ui::setPanel(ui::panel266());          // once, at start-up

ui::StatRows s;                        // content only
s.rows[0] = {"Dist:", ui::num(42.32, 2)};
s.rows[1] = {"Alfa:", ui::num(22.96, 2)};
s.count = 2;
s.footer.time = "20:27";
s.footer.battery = "3.9V";
ui::drawStatRows(display, s);          // display: GxEPD2 (or any Adafruit_GFX target)
```

A template returns `false` and prints `ERROR: …` on Serial (115200) when the
content does not fit, so a screen can first be checked invisibly on a
`GFXcanvas1`.

## How the layout works

All templates are written in **reference pixels of the 2.13"** (250×122) and
work with rows and columns (`ui_layout.h`):

```cpp
Rect r[3];
splitRows(bodyRect(), {ref(21), part(), part()}, r);   // 21 px header + two equal rows

const Column cols[] = {Column(fit()),                   // as wide as the text, left
                       Column(part()),                  // the rest
                       Column(fit(), Align::Right)};    // right-aligned
Table t(r[1], cols, 3, 4, Style(13));                   // 4 rows, digit height 13 px on the 2.13"
t.set(0, 0, "AVG:");
t.set(0, 2, num(57.21, 2));
t.render(gfx, "example");
```

* **Sizes**: `ref(n)` = n pixels on the 2.13", scaled to the active panel;
  `part(w)` = share of the rest; `pct(p)` = percent; `fit()` = width of the
  text; `capw(p)` = percent of the font size (for icons).
* **Alignment**: `Align::Left / Center / Right` per column; vertically
  `VAlign::Middle / Bottom / Top` per table or text group.
* **Font choice**: a text gets the largest font that fits its cell, never
  larger than the requested digit height (`Style(cap)`, also in 2.13" pixels,
  scaled). `Style(0)` = as large as fits. All texts of one table or
  `TextGroup` get the same size. A column can have a smaller size (`scale` in
  percent) or another family.
* A new panel scales automatically: only name and resolution are needed.

## Fonts

All fonts are made by the font generator of the standalone library, rasterized directly in pixels (no hinting), and are named after
their **digit height in pixels**, the size the templates select on:

| Family | Typeface | Use | Example |
|---|---|---|---|
| `bold` | FreeSans Bold | all text; large digits; "MISS" | `SansBold13`, `SansBoldDigits120`, `SansBoldCaps70` |
| `regular` | FreeSans | normal status lines | `SansRegular11` |
| `mono` | FreeMono Bold | labels on the dashboard | `MonoBold14` |
| `wide` | DejaVu Sans Bold | speed below the parameters, decimal ".8" | `WideBoldDigits73` |

Character set per font: `text` (ASCII 0x20–0x7E, so including `@`), `digits`
(`-./0-9:`) or `caps` (A–Z). If a font lacks a character, the template
automatically picks the largest size that has it. The maximum digit height is
127 px (a limit of the Adafruit GFX font format).

`font_sets.cpp` holds the font sets:

* **`kShared`**: the fonts of the 2.13" design (24). Every panel can use them.
* **`k266`** (and later other names): the extra sizes of one panel (now 6).
  Only the set of the selected panel is linked.

## Templates and screens

| Template | Content | Screens |
|---|---|---|
| `drawFooter` | `Footer`: time, date, GPS + satellites, storage, battery | below all runtime and statistics screens (the date is dropped when there is too little room) |
| `drawStatus` | `StatusScreen`: title, 4 lines, bold lines (bitmask), version | 20 runtime screens |
| `drawSleep` | `SleepScreen`: 6 × (label, value, label, value), ID, unit, logos | 3 sleep summaries |
| `drawSpeed` | `SpeedScreen`: tag, style `Font0`/`Font1`/`Large` (+ bar), layout, speed, parameters, progress, time, detail | 15 screens × 4 styles = 60 |
| `drawTwoSecond` | `TwoSecondScreen` | stats 1, B |
| `drawStatRows` | `StatRows`: 1–4 rows label/value | stats 2, 3, C, H, I, J, K |
| `drawRunsOverview` | `RunsOverview` | stats 4 |
| `drawRanking` | `RankScreen`: label, 5 × (speed, time); optionally the other page for equal font size | stats 5, 8, 9, A, D, E, F, G |
| `drawDashboard` | `DashboardScreen` | stats 6 |
| `drawGraph` | `GraphScreen` | stats 7 |

In total per panel 24 + 60 + 20 = **104 screens** with **10 templates** plus
the footer. The `ScreenGallery` example of the standalone library shows all of
them with sample content, and its PC renderer draws them as images without an
ESP32.

## Adding a new panel

1. Make `panel_xxx.cpp` (a copy of `panel_266.cpp`) with name and resolution,
   and put the declaration `const Panel& panelxxx();` in `ui_panel.h`.
2. Find the font sizes the panel lacks with the PC renderer of the standalone
   library, add them as an extra set, generate the fonts and put
   `&fontsets::kxxx` in the panel profile.
3. Check all screens with the PC renderer and on the real display.


# Logos

Sources of the board, sail and ESP-GPS logos on the e-paper (sleep and status screens).

- `epd/213/` and `epd/266/`: the logos at the exact pixel size of each panel resolution, the sources of
  `Fonts/Logos_213.h` (brand logos 44x44, ESP-GPS logo 40x40) and `Fonts/Logos_266.h` (56x56, 50x50).
  The file names are the array names in those headers.
- `sources/`: the original logo files (png, jpeg, svg) the scripts read.
- `tools/`:
  - `maak_epd_bitmaps.py` makes `Logos_213.h`, `Logos_266.h` and the png files in `epd/`
    (needs Pillow, numpy, scipy and resvg-py; it uses `maak_web_logos.py`).
    They read from `sources/`. The output and firmware paths (`OUT`, `FW`) at the top of both scripts
    point to the folders they were made in; adjust them before use.
  - `image2cpp.html`: the browser tool for converting a single image to a C array by hand.
- `vector/`: vector (SVG) versions of the brand logos, for making new sizes or new bitmaps.
  The scripts in `tools/` do not use them.
- `old/`: images that are no longer used by the firmware (satellite signal icons, watermarks of older
  start screens) and an old copy of the change log, kept for reference.

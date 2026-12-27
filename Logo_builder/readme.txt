BITMAP TO BIN
=============

A small Windows program that converts a black-and-white image (for example a
44x44 logo) into a raw .bin file for an ESP32 e-paper display. The output uses
the same layout as image2cpp (Horizontal, 1 bit per pixel, MSB first), so a
44x44 image is exactly 264 bytes (a row is (width+7)/8 bytes, the unused bits at the end of a row are 0).

REQUIREMENTS
------------
- Python 3 for Windows (tkinter is included)
- Pillow:  pip install pillow

START
-----
  python bitmap2bin_gui_en.py

Rename the file to .pyw to start it without a console window.

HOW TO USE
----------
1. Click "Choose image..." and select a PNG, BMP, JPG, GIF or WEBP file.
   The image is scaled to fit (keeping proportions) and centered on a white
   canvas. Transparent areas become white.
2. Move the "Threshold" slider until the preview looks best.
3. Tick "Flip horizontally" and/or "Bit 1 = light" if needed.
4. Check the byte count under the options. For the ESP-GPS the size has to be the size of the logos of the screen: 44x44 (264 bytes) for the 2.13" screen and 56x56 (392 bytes) for the 2.66" screen. A file of another size is ignored !
5. Click "Save as .bin...". For the ESP-GPS, name as Logo1.bin (Board logo) and Logo2.bin (Sail logo) !

OPTIONS
-------
Threshold         0-255. Pixels darker than this value count as dark.
Flip horizontally Mirrors the image left to right (same as "Flip: horizontally"
                  in image2cpp).
Bit 1 = light     Off: dark pixel = bit 1. On: light pixel = bit 1
                  (image2cpp default).
Screen            Quick choice: 2.13" screen = 44x44, 2.66" screen = 56x56 (sets Size).
Size              Canvas size in pixels (8-128). Default 44. Use 44 for the 2.13" screen, 56 for the 2.66" screen.

PREVIEW
-------
The preview is shown flipped horizontally and inverted (white = bit 1), as the
display shows the bits. Use the two checkboxes until the preview looks right,
then save.

BUILD A .EXE (optional)
-----------------------
  pip install pyinstaller pillow
  py -m PyInstaller --onefile --windowed --name Bitmap2Bin bitmap2bin_gui_en.py

The result is in the "dist" folder.

USE ON THE ESP-GPS
----------------
Upload the Logo1.bin and Logo2.bin files to the SD card (in the root). 
When switched off, logos will appear in the sleep-screen. 
The logos are only shown when they are chosen in the configuration: Board_Logo = "SD card (Logo1.bin)" and/or Sail_Logo = "SD card (Logo2.bin)".
If the file is not found on the SD, no logo is shown for that choice.

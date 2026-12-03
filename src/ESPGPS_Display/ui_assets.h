#pragma once
// ESPGPS_Display - bitmaps and icons.

#include "ui_core.h"

namespace ui {

extern const uint8_t* const kLogo64;        // ESP-GPS logo, 64x64
extern const uint8_t* const kBoardLogo48;   // default board logo, 48x48
extern const uint8_t* const kSailLogo48;    // default sail logo, 48x48

// ESP-GPS logo made for the panel (size x size, 1 bits are ink); nullptr:
// the built-in 64x64 logo. drawLogo draws it 1:1 when it fits.
void setLogo(const uint8_t* bitmap, uint8_t size);
// Draws the ESP-GPS logo in a size x size area: the logo of setLogo 1:1
// (centred) when it fits, else the 64x64 logo scaled (nearest neighbour).
void drawLogo(Adafruit_GFX& gfx, int16_t x, int16_t y, uint8_t size);
// Square bitmap (src x src pixels) scaled to size x size.
void drawBitmapScaled(Adafruit_GFX& gfx, int16_t x, int16_t y, const uint8_t* bitmap,
                      uint8_t src, uint8_t size);
// Bitmap scaled to fit (w x h) at (x, y), aspect ratio kept, centred.
void drawBitmapFit(Adafruit_GFX& gfx, int16_t x, int16_t y, int16_t w, int16_t h,
                   const uint8_t* data, uint16_t srcW, uint16_t srcH, uint8_t flags);
// Satellite symbol scaled to size x size (15 = native).
void drawSatellite(Adafruit_GFX& gfx, int16_t x, int16_t y, uint8_t size);
// SD-card outline with contacts and a used-space bar.
void drawStorageIcon(Adafruit_GFX& gfx, int16_t x, int16_t y, uint8_t right,
                     uint8_t bottom, uint8_t corner, uint8_t contacts,
                     const int8_t fill[4]);

}  // namespace ui

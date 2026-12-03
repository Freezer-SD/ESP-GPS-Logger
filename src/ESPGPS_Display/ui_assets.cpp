#include "ui_assets.h"
#include "ui_assets_data.h"

namespace ui {

const uint8_t* const kLogo64 = runtimeLogo;
const uint8_t* const kBoardLogo48 = boardLogo;
const uint8_t* const kSailLogo48 = sailLogo;

static const uint8_t* gLogo = nullptr;
static uint8_t gLogoSize = 0;

void setLogo(const uint8_t* bitmap, uint8_t size) {
  gLogo = bitmap;
  gLogoSize = bitmap ? size : 0;
}

void drawLogo(Adafruit_GFX& gfx, int16_t x0, int16_t y0, uint8_t size) {
  if (gLogo && gLogoSize <= size) {
    const int16_t d = (size - gLogoSize) / 2;
    gfx.drawBitmap(x0 + d, y0 + d, gLogo, gLogoSize, gLogoSize, kBlack);
    return;
  }
  if (size == 64) {
    gfx.drawBitmap(x0, y0, runtimeLogo, 64, 64, kBlack);
    return;
  }
  for (int16_t y = 0; y < size; y++) {
    const int16_t sy = (y * 64 + 32) / size;
    for (int16_t x = 0; x < size; x++) {
      const int16_t sx = (x * 64 + 32) / size;
      const uint8_t value = pgm_read_byte(&runtimeLogo[sy * 8 + sx / 8]);
      if (value & (0x80 >> (sx & 7))) gfx.drawPixel(x0 + x, y0 + y, kBlack);
    }
  }
}

void drawBitmapScaled(Adafruit_GFX& gfx, int16_t x0, int16_t y0, const uint8_t* bitmap,
                      uint8_t src, uint8_t size) {
  if (size == src) {
    gfx.drawBitmap(x0, y0, bitmap, src, src, kBlack);
    return;
  }
  const int16_t stride = (src + 7) / 8;
  for (int16_t y = 0; y < size; y++) {
    const int16_t sy = (y * src + src / 2) / size;
    for (int16_t x = 0; x < size; x++) {
      const int16_t sx = (x * src + src / 2) / size;
      const uint8_t value = pgm_read_byte(&bitmap[sy * stride + sx / 8]);
      if (value & (0x80 >> (sx & 7))) gfx.drawPixel(x0 + x, y0 + y, kBlack);
    }
  }
}

void drawBitmapFit(Adafruit_GFX& gfx, int16_t x0, int16_t y0, int16_t w, int16_t h,
                   const uint8_t* data, uint16_t srcW, uint16_t srcH, uint8_t flags) {
  if (!data || !srcW || !srcH || w <= 0 || h <= 0) return;
  // Largest size that fits, never upscaled by more than the panel needs.
  int32_t dw = w, dh = int32_t(srcH) * w / srcW;
  if (dh > h) {
    dh = h;
    dw = int32_t(srcW) * h / srcH;
  }
  x0 += (w - dw) / 2;
  const int16_t stride = (srcW + 7) / 8;
  for (int16_t y = 0; y < dh; y++) {
    const int16_t sy = int16_t((int32_t(y) * srcH + srcH / 2) / dh);
    for (int16_t x = 0; x < dw; x++) {
      int16_t sx = int16_t((int32_t(x) * srcW + srcW / 2) / dw);
      if (flags & 2) sx = int16_t(srcW - 1 - sx);
      const bool bit = pgm_read_byte(&data[sy * stride + sx / 8]) & (0x80 >> (sx & 7));
      if (bit != bool(flags & 1)) gfx.drawPixel(x0 + x, y0 + y, kBlack);
    }
  }
}

void drawSatellite(Adafruit_GFX& gfx, int16_t x0, int16_t y0, uint8_t size) {
  // The source bitmap is mirrored and inverted.
  for (int16_t dy = 0; dy < size; dy++) {
    const int16_t sy = (dy * 15 + 7) / size;
    for (int16_t dx = 0; dx < size; dx++) {
      const int16_t sx = 14 - (dx * 15 + 7) / size;
      const uint8_t value = pgm_read_byte(&satelliteIcon15[sy * 2 + sx / 8]);
      if (!(value & (0x80 >> (sx & 7)))) gfx.drawPixel(x0 + dx, y0 + dy, kBlack);
    }
  }
}

void drawStorageIcon(Adafruit_GFX& gfx, int16_t x, int16_t y, uint8_t right,
                     uint8_t bottom, uint8_t corner, uint8_t contacts,
                     const int8_t fill[4]) {
  const int16_t cut = right - corner;  // start of the clipped corner
  gfx.drawLine(x, y, x + cut, y, kBlack);
  gfx.drawLine(x + cut, y, x + right, y + corner, kBlack);
  gfx.drawLine(x + right, y + corner, x + right, y + bottom, kBlack);
  gfx.drawLine(x + right, y + bottom, x, y + bottom, kBlack);
  gfx.drawLine(x, y + bottom, x, y, kBlack);
  for (uint8_t i = 1; i <= contacts; i++)
    gfx.drawLine(x + 2 * i, y + 2, x + 2 * i, y + 3, kBlack);
  gfx.fillRect(x + fill[0], y + fill[1], fill[2], fill[3], kBlack);
}

}  // namespace ui

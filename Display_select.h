#ifndef DISPLAY_SELECT_H
#define DISPLAY_SELECT_H
// Choice of the e-paper display. One firmware (bin) per panel resolution,
// see PANEL_RES_213 / PANEL_RES_266 / SINGLE_PANEL in Definitions.h:
//  - 2.13" bin: all 2.13" types (same 250x122 resolution); the type comes from
//    "display" in config.txt and is kept in NVS, so it is known at the next
//    start before the SD card is read. With SINGLE_PANEL only that driver.
//  - 2.66" bin: the 2.66" BN panel only.
// This header is also included by the GxEPD2 drivers in src/GxEPD2/epd, so
// that only the drivers of this bin are compiled.
#include "Definitions.h"

// Values of "display" in config.txt.
#define DISPLAY_213_BN 0    // DEPG0213BN  (SSD1680)  LilyGo T5 2.13" current
#define DISPLAY_213_B74 1   // GDEM0213B74 (SSD1680)
#define DISPLAY_213_B73 2   // GDEH0213B73 (SSD1675B)
#define DISPLAY_213_B72 3   // GDE0213B72  (IL3897)
#define DISPLAY_213_B1 4    // GDE0213B1   (IL3895)  oldest T5
#define DISPLAY_266_BN 10   // DEPG0266BN  (SSD1680)  LilyGo T5 2.66" (T92)

#if defined(PANEL_RES_213) && defined(PANEL_RES_266)
#error "Choose one of PANEL_RES_213 and PANEL_RES_266 in Definitions.h"
#endif
#if !defined(PANEL_RES_213) && !defined(PANEL_RES_266)
#error "Choose PANEL_RES_213 or PANEL_RES_266 in Definitions.h"
#endif

#if defined(PANEL_RES_266)
#define FIXED_DISPLAY_TYPE DISPLAY_266_BN  // the only 2.66" type
#elif defined(SINGLE_PANEL)
#if SINGLE_PANEL < DISPLAY_213_BN || SINGLE_PANEL > DISPLAY_213_B1
#error "SINGLE_PANEL must be one of DISPLAY_213_BN, _B74, _B73, _B72, _B1"
#endif
#define FIXED_DISPLAY_TYPE SINGLE_PANEL
#elif !defined(AUTO_UPLOAD_SPEEDSURF)
#error "The small partition (no AUTO_UPLOAD_SPEEDSURF) has room for one display driver: set SINGLE_PANEL in Definitions.h"
#endif

// Type used by the 2.13" bin when nothing is stored yet (first start). It is
// then stored in NVS until config.txt or the web page says otherwise.
#ifndef DISPLAY_DEFAULT
#define DISPLAY_DEFAULT DISPLAY_213_B74
#endif

// Drivers in this bin (used by src/GxEPD2/epd/*.cpp and Display_select.cpp).
#ifdef FIXED_DISPLAY_TYPE
#define DISPLAY_HAS(type) (FIXED_DISPLAY_TYPE == (type))
#else
#define DISPLAY_HAS(type) ((type) <= DISPLAY_213_B1)
#endif

#ifdef __cplusplus
#include <Arduino.h>
#include <Adafruit_GFX.h>

uint8_t displayType();                 // active type
bool displayTypeValid(int type);       // type is in this bin
void displaySetType(int type);         // from config.txt; stored in NVS when changed
// 2.66": GPIO19 is the display DC line, not a button. Known at compile time.
constexpr bool displayIs266() {
#ifdef PANEL_RES_266
  return true;
#else
  return false;
#endif
}
const char* displayName(int type);     // "E-paper 213B74"
const char* displayShort(int type);    // "B74", "BN266"

// The display (GxEPD2), created for the active type on first use. Paged
// drawing:  epdBegin(full);  do { ...draw on epd()... } while (epdNextPage());
Adafruit_GFX& epd();
void epdInit();                        // (re)initialise after power-up / deep sleep
void epdBegin(bool fullRefresh);       // start a new screen
bool epdNextPage();
void epdPowerOff();                    // before deep sleep
#endif

#endif

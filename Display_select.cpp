// Choice of the e-paper display, see Display_select.h.
#define ENABLE_GxEPD2_GFX 1  // common base class GxEPD2_GFX for all drivers
#include "Display_select.h"
#include <Preferences.h>
#include "src/GxEPD2/GxEPD2_BW.h"  // only the drivers in use, see src/GxEPD2

extern int RTC_screen_orientation;

// Shown on the boot screen and the web page.
char E_paper_version[16] = "E-paper";
extern char SW_version[16];
extern const char SW_version_base[];

namespace {

// Pins of the LilyGo boards.
constexpr int8_t kCs = 5;
constexpr int8_t kDc213 = 17, kRst213 = 16, kBusy213 = 4;
constexpr int8_t kDc266 = 19, kRst266 = 4, kBusy266 = 34;

RTC_DATA_ATTR int8_t rtcDisplayType = -1;  // survives deep sleep
GxEPD2_GFX* gDisplay = nullptr;
int8_t gDisplayFor = -1;

// Border (the frame around the pixels, register 0x3C on the SSD1680).
// GxEPD2 sets 0x05 once at init: the border then also follows every partial
// refresh, and with the fast partial waveform it slowly turns grey. Now it is
// driven white with each full refresh and left alone with partial ones
// (0x80 = VCOM, as in the Good Display examples).
#ifndef EPD_BORDER_FULL
#define EPD_BORDER_FULL 0x05
#endif
#ifndef EPD_BORDER_PARTIAL
#define EPD_BORDER_PARTIAL 0x80
#endif
void (*gBorder)(uint8_t) = nullptr;

template <class D>
class Bordered : public D {
 public:
  explicit Bordered(const D& d) : D(d) {}
  void border(uint8_t value) {
    // Before the first init or while in deep sleep, the init writes 0x05 and
    // the first update is a full one anyway.
    if (!this->_init_display_done || this->_hibernating) return;
    this->_writeCommand(0x3C);
    this->_writeData(value);
  }
};

template <class D>
GxEPD2_GFX* makeBordered(const D& driver) {
  static GxEPD2_BW<Bordered<D>, D::HEIGHT>* instance = nullptr;
  instance = new GxEPD2_BW<Bordered<D>, D::HEIGHT>(Bordered<D>(driver));
  gBorder = [](uint8_t value) { instance->epd2.border(value); };
  return instance;
}

// Only the drivers of this bin are compiled (DISPLAY_HAS, Display_select.h).
GxEPD2_GFX* create(uint8_t type) {
  gBorder = nullptr;
  switch (type) {
#if DISPLAY_HAS(DISPLAY_213_BN)
    case DISPLAY_213_BN:
      return makeBordered(GxEPD2_213_BN(kCs, kDc213, kRst213, kBusy213));
#endif
#if DISPLAY_HAS(DISPLAY_213_B74)
    case DISPLAY_213_B74:
      return makeBordered(GxEPD2_213_B74(kCs, kDc213, kRst213, kBusy213));
#endif
#if DISPLAY_HAS(DISPLAY_213_B73)
    case DISPLAY_213_B73:
      return new GxEPD2_BW<GxEPD2_213_B73, GxEPD2_213_B73::HEIGHT>(
          GxEPD2_213_B73(kCs, kDc213, kRst213, kBusy213));
#endif
#if DISPLAY_HAS(DISPLAY_213_B72)
    case DISPLAY_213_B72:
      return new GxEPD2_BW<GxEPD2_213_B72, GxEPD2_213_B72::HEIGHT>(
          GxEPD2_213_B72(kCs, kDc213, kRst213, kBusy213));
#endif
#if DISPLAY_HAS(DISPLAY_213_B1)
    case DISPLAY_213_B1:
      return new GxEPD2_BW<GxEPD2_213, GxEPD2_213::HEIGHT>(
          GxEPD2_213(kCs, kDc213, kRst213, kBusy213));
#endif
#if DISPLAY_HAS(DISPLAY_266_BN)
    case DISPLAY_266_BN:
      return makeBordered(GxEPD2_266_BN(kCs, kDc266, kRst266, kBusy266));
#endif
    default:
      return nullptr;  // not reached: displayType() is always valid
  }
}

}  // namespace

bool displayTypeValid(int type) {
#ifdef FIXED_DISPLAY_TYPE
  return type == FIXED_DISPLAY_TYPE;
#else
  return type >= DISPLAY_213_BN && type <= DISPLAY_213_B1;
#endif
}

// Short type for the version text, as in the former bin names.
const char* displayShort(int type) {
  switch (type) {
    case DISPLAY_213_BN: return "BN";
    case DISPLAY_213_B74: return "B74";
    case DISPLAY_213_B73: return "B73";
    case DISPLAY_213_B72: return "B72";
    case DISPLAY_213_B1: return "B1";
    case DISPLAY_266_BN: return "BN266";
    default: return "?";
  }
}

static void setNames(int type) {
  strlcpy(E_paper_version, displayName(type), sizeof(E_paper_version));
  snprintf(SW_version, 16, "%s%s", SW_version_base, displayShort(type));  // e.g. "V 7.2iB74", as before
}

const char* displayName(int type) {
  switch (type) {
    case DISPLAY_213_BN: return "E-paper 213BN";
    case DISPLAY_213_B74: return "E-paper 213B74";
    case DISPLAY_213_B73: return "E-paper 213B73";
    case DISPLAY_213_B72: return "E-paper 213B72";
    case DISPLAY_213_B1: return "E-paper 213B1";
    case DISPLAY_266_BN: return "E-paper 266BN";
    default: return "E-paper ?";
  }
}

uint8_t displayType() {
#ifdef FIXED_DISPLAY_TYPE
  static bool named = false;  // RAM, not RTC: the names are lost in deep sleep
  if (!named) {
    named = true;
    rtcDisplayType = FIXED_DISPLAY_TYPE;
    setNames(FIXED_DISPLAY_TYPE);
  }
  return FIXED_DISPLAY_TYPE;
#else
  if (!displayTypeValid(rtcDisplayType)) {
    Preferences prefs;
    prefs.begin("display", false);
    rtcDisplayType = prefs.getUChar("type", 0xFF);
    if (!displayTypeValid(rtcDisplayType)) {  // first start: store the default
      rtcDisplayType = DISPLAY_DEFAULT;
      prefs.putUChar("type", uint8_t(rtcDisplayType));
    }
    prefs.end();
  }
  setNames(rtcDisplayType);
  return uint8_t(rtcDisplayType);
#endif
}

void displaySetType(int type) {
#ifdef FIXED_DISPLAY_TYPE
  (void)type;  // one type in this bin, config.txt is ignored
#else
  if (!displayTypeValid(type) || type == displayType()) return;
  Preferences prefs;
  prefs.begin("display", false);
  prefs.putUChar("type", uint8_t(type));
  prefs.end();
  rtcDisplayType = int8_t(type);
  setNames(type);
  Serial.printf("Display type changed to %s\n", E_paper_version);
#endif
}

static GxEPD2_GFX& display2() {
  const uint8_t type = displayType();
  if (!gDisplay || gDisplayFor != type) {
    // Type changed in config.txt: a new driver, no restart needed. The old
    // object is left (GxEPD2_GFX has no virtual destructor); this happens
    // at most once per start.
    gDisplay = create(type);
    gDisplayFor = int8_t(type);
    gDisplay->init(0);
  }
  return *gDisplay;
}

Adafruit_GFX& epd() { return display2(); }

void epdInit() {
  if (displayIs266()) {  // display power on the 2.66" board
    pinMode(12, OUTPUT);
    digitalWrite(12, HIGH);
  }
  GxEPD2_GFX& d = display2();
  // initial = false: GxEPD2 otherwise first clears the panel to white with an extra full
  // refresh (5 s on the BN) before the first screen after every power-up or wake-up.
  // The first screen is always a full refresh that writes both panel buffers (show()).
  d.init(0, false, 10, false);
  d.setRotation(2 * RTC_screen_orientation + 1);
}

void epdBegin(bool fullRefresh) {
  GxEPD2_GFX& d = display2();
  d.setRotation(2 * RTC_screen_orientation + 1);
  if (fullRefresh) d.setFullWindow();
  else d.setPartialWindow(0, 0, d.width(), d.height());
  if (gBorder) gBorder(fullRefresh ? EPD_BORDER_FULL : EPD_BORDER_PARTIAL);
  d.firstPage();
}

bool epdNextPage() { return display2().nextPage(); }

void epdPowerOff() {
  if (gDisplay) gDisplay->hibernate();
}

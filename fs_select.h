#pragma once
// Internal flash file system (LittleFS): the place for the files when there is
// no SD card. Leave it out with NO_LITTLEFS (Definitions.h); LITTLEFS_OK is
// then always false, so all its code is left out of the firmware and the
// logger needs an SD card to log.
#include "Definitions.h"
#ifdef NO_LITTLEFS
#include <SD_MMC.h>
#define LITTLEFS SD_MMC  // only in code that runs when LITTLEFS_OK is true, never
constexpr bool LITTLEFS_OK = false;
#else
#include <LITTLEFS.h>
extern bool LITTLEFS_OK;
#endif

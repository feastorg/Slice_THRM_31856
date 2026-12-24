// Host stand-in: records whether the watchdog is on and counts resets. The reset
// flags start with WDRF set, as after a watchdog reset: until it is cleared the
// watchdog cannot be turned off.
#pragma once
#include <stdint.h>
#define WDTO_1S 6
inline bool hostWdtOn = false;
inline int hostWdtResets = 0;
inline uint8_t MCUSR = 0x08;
inline bool hostWdtWentOff = false;
inline void wdt_disable()
{
    hostWdtOn = MCUSR & 0x08;
    hostWdtWentOff = !hostWdtOn;
}
inline void wdt_enable(int) { hostWdtOn = true; }
inline void wdt_reset() { hostWdtResets++; }

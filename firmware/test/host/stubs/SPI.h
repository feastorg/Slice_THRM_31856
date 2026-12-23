// Host stand-in for SPI: each byte goes to the test's hostSpi hook.
#pragma once
#include <stdint.h>
#define MSBFIRST 1
#define SPI_MODE0 0x00
#define SPI_MODE1 0x04
struct SPISettings
{
    uint32_t clock;
    uint8_t mode;
    SPISettings(uint32_t c, uint8_t, uint8_t m) : clock(c), mode(m) {}
};
inline uint8_t (*hostSpi)(uint8_t out) = nullptr;
struct SPIClass
{
    SPISettings last{0, 0, 0xFF};
    void begin() {}
    void beginTransaction(SPISettings s) { last = s; }
    void endTransaction() {}
    uint8_t transfer(uint8_t v) { return hostSpi ? hostSpi(v) : 0; }
};
inline SPIClass SPI;

// The MAX31856's registers (data sheet 19-7534 Rev 0, Tables 2, 3 and 6).
#pragma once
#include <math.h>
#include <stdint.h>

// Registers 00h to 0Fh are read in one burst; a write adds 80h.
enum : uint8_t
{
    REG_CR0 = 0x00,
    REG_CR1 = 0x01,
    REG_MASK = 0x02,
    REG_CJTO = 0x09,
    REG_CJTH = 0x0A,
    REG_LTCBH = 0x0C,
    REG_SR = 0x0F,
    REG_COUNT = 0x10,
    REG_WRITE = 0x80,
};

// CR1 bits 3 to 0.
enum : uint8_t { TC_B, TC_E, TC_J, TC_K, TC_N, TC_R, TC_S, TC_T };

// Conversions run continuously, with an open-circuit test every 16th, set for
// leads under 5 kohm.
static const uint8_t CR0_RUN = 0x80 | 0x10;
static const uint8_t CR0_50HZ = 0x01;
// OPEN and OV/UV pull the FAULT pin low; the thresholds stay masked.
static const uint8_t MASK_OPEN_OVUV = 0xFC;

enum State : uint8_t
{
    OK,
    FAULT,        // the fault register is not 0
    STALE,        // no new conversion since the last read
    STARTING,     // configured, and not yet tested for an open circuit
    NO_CONVERTER, // the configuration does not read back
};

struct Max31856Reading
{
    float celsius;      // NAN unless state is OK
    float coldJunction; // NAN in STARTING and NO_CONVERTER, or out of range
    uint8_t sr;         // the fault register, 0 in NO_CONVERTER
    State state;
};

// The configuration reads back. A missing converter reads as all 0, since R25
// pulls SDO down, and one that lost its supply as its defaults (CR0 00h).
inline bool max31856Configured(const uint8_t *r, uint8_t cr0, uint8_t type)
{
    // The reserved bits, CR1 bit 7 and MASK bits 7 and 6, are left out.
    return r[REG_CR0] == cr0 && (r[REG_CR1] & 0x7F) == type &&
           (r[REG_MASK] & 0x3F) == (MASK_OPEN_OVUV & 0x3F);
}

// r holds registers 00h to 0Fh of a configured converter; fresh is DRDY low
// before they were read.
inline Max31856Reading max31856Decode(const uint8_t *r, bool fresh)
{
    Max31856Reading out = {NAN, NAN, r[REG_SR], OK};
    if (out.sr)
        out.state = FAULT;
    else if (!fresh)
        out.state = STALE;
    // Signed, 1/256 °C per LSB of the two bytes.
    if (!(out.sr & 0x80))
        out.coldJunction = (int16_t)((uint16_t)r[REG_CJTH] << 8 | r[REG_CJTH + 1]) / 256.0f;
    // Signed, 19 bits from the top of three bytes, 2^-7 °C each.
    if (out.state == OK)
        out.celsius = (int32_t)((uint32_t)r[REG_LTCBH] << 24 | (uint32_t)r[REG_LTCBH + 1] << 16 |
                                (uint32_t)(r[REG_LTCBH + 2] & 0xE0) << 8) / 1048576.0f;
    return out;
}

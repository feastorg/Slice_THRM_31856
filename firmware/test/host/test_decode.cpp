// max31856Decode against the data sheet's Tables 2 and 3.
#include "check.h"
#include "max31856.h"

static Max31856Reading decode(uint32_t tc24, uint16_t cj16, uint8_t sr = 0, bool fresh = true)
{
    const uint8_t r[REG_COUNT] = {
        0x90, TC_K, 0xFC, 0x7F, 0xC0, 0x7F, 0xFF, 0x80, 0, 0, (uint8_t)(cj16 >> 8), (uint8_t)cj16,
        (uint8_t)(tc24 >> 16), (uint8_t)(tc24 >> 8), (uint8_t)tc24, sr};
    return max31856Decode(r, fresh);
}

int main()
{
    const struct { uint32_t bits; float c; } table3[] = {
        {0x640000, 1600.0f}, {0x3E8000, 1000.0f}, {0x064F00, 100.9375f}, {0x019000, 25.0f},
        {0x000100, 0.0625f}, {0x000000, 0.0f},    {0xFFFF00, -0.0625f},  {0xFFFC00, -0.25f},
        {0xFFF000, -1.0f},   {0xF06000, -250.0f},
        {0x000020, 0.0078125f},  // the LSB
        {0x00003F, 0.0078125f},  // the five bits below it mean nothing
    };
    for (const auto &t : table3)
    {
        CHECK(decode(t.bits, 0).celsius == t.c);
        CHECK(decode(t.bits, 0).state == OK);
    }
    const struct { uint16_t bits; float c; } table2[] = {
        {0x7FFC, 127.984375f}, {0x7F00, 127.0f}, {0x7D00, 125.0f}, {0x4000, 64.0f}, {0x1900, 25.0f},
        {0x0080, 0.5f}, {0x0004, 0.015625f}, {0x0000, 0.0f}, {0xFF80, -0.5f}, {0xE700, -25.0f}, {0xC900, -55.0f},
    };
    for (const auto &t : table2)
        CHECK(decode(0, t.bits).coldJunction == t.c);

    // Any fault bit takes the temperature away.
    for (int bit = 0; bit < 8; bit++)
    {
        const Max31856Reading r = decode(0x019000, 0x1900, 1 << bit);
        CHECK(isnan(r.celsius) && r.state == FAULT && r.sr == 1 << bit);
        CHECK(bit == 7 ? isnan(r.coldJunction) : r.coldJunction == 25.0f);
    }
    // So does a missing conversion.
    CHECK(isnan(decode(0x019000, 0x1900, 0, false).celsius));
    CHECK(decode(0x019000, 0x1900, 0, false).state == STALE);

    // Each configuration register alone tells a converter that is not set up.
    uint8_t regs[REG_COUNT] = {0x90, TC_K, 0xFC};
    CHECK(max31856Configured(regs, 0x90, TC_K));
    for (int i = 0; i < 3; i++)
    {
        regs[i] ^= 0x01;
        CHECK(!max31856Configured(regs, 0x90, TC_K));
        regs[i] ^= 0x01;
    }
    regs[REG_CR1] |= 0x80; // reserved bits
    regs[REG_MASK] &= 0x3F;
    CHECK(max31856Configured(regs, 0x90, TC_K));
    return checkReport("test_decode");
}

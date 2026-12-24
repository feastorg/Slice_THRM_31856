// The firmware against four model converters on the board's pins.
#include <Arduino.h>
#include "check.h"
#define CJ_OFFSETS 0, 16, -24, -128
#include "../../src/main.cpp"

struct Chip
{
    bool fitted = true;
    bool converting = true;
    uint8_t reg[16];
    Chip() { reset(); }
    void reset()
    {
        const uint8_t d[16] = {0, 3, 0xFF, 0x7F, 0xC0, 0x7F, 0xFF, 0x80};
        memcpy(reg, d, 16);
    }
    void set(uint32_t tc24, uint16_t cj16)
    {
        reg[10] = cj16 >> 8, reg[11] = cj16;
        reg[12] = tc24 >> 16, reg[13] = tc24 >> 8, reg[14] = tc24;
    }
};
static Chip chip[4];
static int address = -1;
static bool stuckHigh = false;
static bool notchChangedRunning = false;

static int selected()
{
    int sel = -1, count = 0;
    for (int i = 0; i < 4; i++)
        if (hostLevel[6 + i] == LOW)
        {
            sel = i;
            count++;
        }
    CHECK(count == 1);
    return sel;
}
static void onWrite(uint8_t pin, uint8_t v)
{
    if (pin >= 6 && pin <= 9 && v == LOW)
        address = -1;
}
static uint8_t spi(uint8_t out)
{
    Chip &c = chip[selected()];
    if (stuckHigh)
        return 0xFF;
    if (!c.fitted)
        return 0;
    if (address < 0)
    {
        address = out;
        return 0;
    }
    uint8_t in = 0;
    const int r = address & 0x7F;
    if (address & 0x80)
    {
        if (r == 0 && (c.reg[0] & 0x80) && ((c.reg[0] ^ out) & 1))
            notchChangedRunning = true;
        c.reg[r] = out;
    }
    else
        in = c.reg[r & 15];
    address++;
    return in;
}
// The 4053: D10 low passes FAULT1 and FAULT3, high FAULT2 and FAULT4.
static void onAnalog(uint8_t pin)
{
    const int ch = (pin == A7 ? 0 : 2) + (hostLevel[10] == HIGH ? 1 : 0);
    const uint8_t *r = chip[ch].reg;
    hostAnalog[pin] = (r[15] & ~r[2] & 0x3F) ? 5 : 675;
}
static void run(int ms)
{
    static const int DRDY[4] = {A3, A2, A1, A0};
    while (ms--)
    {
        hostMs++;
        for (int i = 0; i < 4; i++)
            hostLevel[DRDY[i]] = chip[i].fitted && chip[i].converting && (chip[i].reg[0] & 0x80) ? LOW : HIGH;
        loop();
    }
}
static bool printed(const char *s) { return Serial.out.find(s) != std::string::npos; }
static void scan()
{
    Serial.out.clear();
    run(500);
}

int main()
{
    hostSpi = spi;
    hostOnWrite = onWrite;
    hostOnAnalogRead = onAnalog;
    chip[0].reg[0] = 0x91; // still running at 50 Hz from before a reset of the Nano
    for (Chip &c : chip)
        c.set(0x019000, 0x1880);
    hostLevel[2] = LOW;
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    CHECK(hostMode[2] == INPUT);
    CHECK(hostMode[10] == OUTPUT);
    for (int p = 6; p <= 9; p++)
        CHECK(hostMode[p] == OUTPUT && hostLevel[p] == HIGH);
    CHECK(hostWdtWentOff && hostWdtOn);
    CHECK(SPI.last.mode == SPI_MODE1 && SPI.last.clock <= 2000000);
    CHECK(!notchChangedRunning);
    for (const Chip &c : chip)
        CHECK(c.reg[0] == 0x90 && c.reg[1] == 3 && c.reg[2] == 0xFC);
    // Two's complement, 1/16 °C per LSB.
    CHECK(chip[0].reg[9] == 0x00 && chip[1].reg[9] == 0x10);
    CHECK(chip[2].reg[9] == 0xE8 && chip[3].reg[9] == 0x80);

    // No temperature until an open-circuit test has run.
    scan();
    CHECK(printed("CH1 tc:nan cj:nan sr:0x00 pin:0 starting\r\n"));
    run(1000);

    chip[1].reg[15] = 0x01; // open, channel 2
    chip[2].set(0xFFF000, 0xF600);
    chip[3].fitted = false;
    scan();
    CHECK(printed("CH1 tc:25.00 cj:24.50 sr:0x00 pin:0 ok\r\n"));
    CHECK(printed("CH2 tc:nan cj:24.50 sr:0x01 pin:1 fault\r\n"));
    CHECK(printed("CH3 tc:-1.00 cj:-10.00 sr:0x00 pin:0 ok\r\n"));
    CHECK(printed("CH4 tc:nan cj:nan sr:0x00 pin:0 no-converter\r\n"));

    // OV/UV on channel 3 reaches A6 with D10 low.
    chip[2].reg[15] = 0x02;
    scan();
    CHECK(printed("CH3 tc:nan cj:-10.00 sr:0x02 pin:1 fault\r\n"));
    CHECK(printed("CH1 tc:25.00 cj:24.50 sr:0x00 pin:0 ok\r\n"));
    chip[2].reg[15] = 0;

    // Conversions stopped.
    chip[0].converting = false;
    scan();
    CHECK(printed("CH1 tc:nan cj:24.50 sr:0x00 pin:0 stale\r\n"));
    chip[0].converting = true;

    // A converter that lost its supply is configured again, and channel 4
    // comes back once fitted.
    chip[0].reset();
    chip[0].set(0, 0);
    chip[3].fitted = true;
    scan();
    CHECK(printed("CH1 tc:nan cj:nan sr:0x00 pin:0 no-converter\r\n"));
    CHECK(chip[0].reg[0] == 0x90 && chip[0].reg[2] == 0xFC);
    scan();
    CHECK(printed("CH1 tc:nan cj:nan sr:0x00 pin:0 starting\r\n"));
    chip[0].set(0x019000, 0x1880);
    run(1500);
    scan();
    CHECK(printed("CH1 tc:25.00"));
    CHECK(printed("CH4 tc:25.00"));

    // A lost cold-junction offset is not printed over: the converter is set up again.
    chip[2].reg[9] = 0;
    scan();
    CHECK(printed("CH3 tc:nan cj:nan sr:0x00 pin:0 no-converter\r\n"));
    CHECK(chip[2].reg[9] == 0xE8);
    run(2000);
    scan();
    CHECK(printed("CH3 tc:-1.00"));

    // SDO stuck high.
    stuckHigh = true;
    scan();
    for (const char *s : {"CH1 tc:nan", "CH2 tc:nan", "CH3 tc:nan", "CH4 tc:nan"})
        CHECK(printed(s));
    CHECK(!printed("ok"));
    stuckHigh = false;

    // The longest line fits the transmit buffer, and nothing is printed while
    // the buffer is busy.
    reading[0] = {-200.0f, -55.0f, 0xFF, NO_CONVERTER};
    Serial.out.clear();
    printChannel(0);
    CHECK(Serial.out.size() <= 63);
    Serial.room = 10;
    scan();
    CHECK(Serial.out.empty());
    Serial.room = SERIAL_TX_BUFFER_SIZE - 1;

    // The e-stop shows on the LED.
    CHECK(bsc_host_led_frame[1] == 50 && bsc_host_led_frame[0] == 0);
    hostLevel[2] = HIGH;
    run(40);
    CHECK(bsc_host_led_frame[1] == 0 && bsc_host_led_frame[0] == 25);
    CHECK(hostWdtResets > 0);
    return checkReport("test_firmware");
}

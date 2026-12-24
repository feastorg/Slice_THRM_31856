// Slice_THRM_31856: four thermocouples through MAX31856 converters.
//
// Serial, 115200 baud, one line per channel every 500 ms:
//   CH1 tc:25.13 cj:24.50 sr:0x00 pin:0 ok
// tc and cj are the linearised and the cold-junction temperature in °C, sr the
// fault register, and pin is 1 while the converter pulls its FAULT line low.
// tc is nan whenever the last word is not ok.
#include <Arduino.h>
#include <SPI.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

#include "max31856.h"

#ifndef TC_TYPES
#define TC_TYPES TC_K, TC_K, TC_K, TC_K
#endif
// Added to each channel's cold junction, in 1/16 °C.
#ifndef CJ_OFFSETS
#define CJ_OFFSETS 0, 0, 0, 0
#endif
#ifdef MAINS_50HZ
static const uint8_t NOTCH = CR0_50HZ;
#else
static const uint8_t NOTCH = 0;
#endif

static const uint8_t CHANNELS = 4;
static const uint8_t TC_TYPE[] = {TC_TYPES};
static_assert(sizeof TC_TYPE == CHANNELS, "TC_TYPES needs one type per channel");
static const int8_t CJ_OFFSET[] = {CJ_OFFSETS};
static_assert(sizeof CJ_OFFSET == CHANNELS, "CJ_OFFSETS needs one offset per channel");
static const uint8_t CS_PIN[CHANNELS] = {6, 7, 8, 9};
static const uint8_t DRDY_PIN[CHANNELS] = {A3, A2, A1, A0};
static const uint8_t ESTOP_PIN = 2;
// U2 passes FAULT1 and FAULT3 to A7 and A6 with D10 low, FAULT2 and FAULT4
// with D10 high.
static const uint8_t FAULT_SW = 10;
static const uint8_t FAULT_PIN[CHANNELS] = {A7, A7, A6, A6};
// Halfway between an idle line's 3.3 V and 0 V, on the 5 V ADC.
static const int FAULT_LOW = 338;

static const unsigned long SCAN_MS = 500;
// The first conversion, 185 ms at most, then 15 of 110 ms and the open-circuit
// test's 15 ms (50 Hz maxima): by then one test has run.
static const unsigned long START_MS = 1850;

// Bus e-stop, LOW = stop. No internal pull-up: it would hold an open line at
// run. The board drives no outputs, so a stop only shows; readings go on.
static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLed statusLed;

static Max31856Reading reading[CHANNELS];
static bool faultPin[CHANNELS];
static bool starting[CHANNELS];
static unsigned long startedMs[CHANNELS];

static void select(uint8_t ch)
{
    // The chip takes mode 1 or 3 and up to 5 MHz.
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE1));
    digitalWrite(CS_PIN[ch], LOW);
}

static void deselect(uint8_t ch)
{
    digitalWrite(CS_PIN[ch], HIGH);
    SPI.endTransaction();
}

static void writeReg(uint8_t ch, uint8_t reg, uint8_t value)
{
    select(ch);
    SPI.transfer(reg | REG_WRITE);
    SPI.transfer(value);
    deselect(ch);
}

static void readRegs(uint8_t ch, uint8_t *regs)
{
    select(ch);
    SPI.transfer(REG_CR0);
    for (uint8_t i = 0; i < REG_COUNT; i++)
        regs[i] = SPI.transfer(0);
    deselect(ch);
}

static void configure(uint8_t ch)
{
    // The filter may change only while conversions are off, and the converter
    // keeps running through a reset of the Nano alone: stop it first.
    uint8_t regs[REG_COUNT];
    readRegs(ch, regs);
    writeReg(ch, REG_CR0, regs[REG_CR0] & CR0_50HZ);
    writeReg(ch, REG_CR0, NOTCH);
    writeReg(ch, REG_CR1, TC_TYPE[ch]);
    writeReg(ch, REG_MASK, MASK_OPEN_OVUV);
    writeReg(ch, REG_CJTO, CJ_OFFSET[ch]);
    writeReg(ch, REG_CR0, CR0_RUN | NOTCH);
    starting[ch] = true;
    startedMs[ch] = millis();
}

static void readChannel(uint8_t ch)
{
    const bool fresh = digitalRead(DRDY_PIN[ch]) == LOW;
    uint8_t regs[REG_COUNT];
    readRegs(ch, regs);
    if (!max31856Configured(regs, CR0_RUN | NOTCH, TC_TYPE[ch]) ||
        (int8_t)regs[REG_CJTO] != CJ_OFFSET[ch])
    {
        reading[ch] = {NAN, NAN, 0, NO_CONVERTER};
        configure(ch);
        return;
    }
    if (starting[ch] && millis() - startedMs[ch] < START_MS)
    {
        reading[ch] = {NAN, NAN, regs[REG_SR], STARTING};
        return;
    }
    starting[ch] = false;
    reading[ch] = max31856Decode(regs, fresh);
}

static void readFaultPins()
{
    for (uint8_t ch = 0; ch < CHANNELS; ch++)
    {
        digitalWrite(FAULT_SW, ch % 2 ? HIGH : LOW);
        analogRead(FAULT_PIN[ch]); // the line is 10 kohm: let the ADC input settle
        faultPin[ch] = analogRead(FAULT_PIN[ch]) < FAULT_LOW;
    }
}

// At most 58 characters, so it fits the empty transmit buffer.
static void printChannel(uint8_t ch)
{
    const Max31856Reading &r = reading[ch];
    Serial.print(F("CH"));
    Serial.print(ch + 1);
    Serial.print(F(" tc:"));
    Serial.print(r.celsius);
    Serial.print(F(" cj:"));
    Serial.print(r.coldJunction);
    Serial.print(r.sr < 0x10 ? F(" sr:0x0") : F(" sr:0x"));
    Serial.print(r.sr, HEX);
    Serial.print(F(" pin:"));
    Serial.print(faultPin[ch] ? 1 : 0);
    Serial.println(r.state == OK         ? F(" ok")
                   : r.state == FAULT    ? F(" fault")
                   : r.state == STALE    ? F(" stale")
                   : r.state == STARTING ? F(" starting")
                                         : F(" no-converter"));
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    for (uint8_t ch = 0; ch < CHANNELS; ch++)
    {
        digitalWrite(CS_PIN[ch], HIGH);
        pinMode(CS_PIN[ch], OUTPUT);
        pinMode(DRDY_PIN[ch], INPUT);
    }
    // D10 is the AVR's SS pin: an output, so SPI stays master.
    pinMode(FAULT_SW, OUTPUT);
    SPI.begin();
    estop.begin();
    statusLed.begin();
    statusLed.set(bsc::StatusLed::Boot);
    Serial.begin(115200);
    for (uint8_t ch = 0; ch < CHANNELS; ch++)
        configure(ch);
    bsc::bootWait(estop, 1000, nullptr);
    wdt_enable(WDTO_1S);
}

void loop()
{
    wdt_reset();
    estop.poll(millis());
    statusLed.set(bsc::StatusLed::stateFor(estop.asserted(), false));

    static unsigned long lastScan = 0;
    static uint8_t toPrint = CHANNELS;
    if (millis() - lastScan >= SCAN_MS)
    {
        lastScan = millis();
        for (uint8_t ch = 0; ch < CHANNELS; ch++)
            readChannel(ch);
        readFaultPins();
        toPrint = 0;
    }
    // One line per pass, once the last has gone out, so printing never waits.
    if (toPrint < CHANNELS && Serial.availableForWrite() == SERIAL_TX_BUFFER_SIZE - 1)
        printChannel(toPrint++);
}

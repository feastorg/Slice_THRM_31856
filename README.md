# 4-Channel Thermocouple, MAX31856 (THRM_31856)

A BREAD Slice that reads four thermocouples. Each channel has its own
MAX31856 (cold-junction compensated, linearized, types B/E/J/K/N/R/S/T),
read by the slice's Arduino Nano over one shared SPI bus. The converters run
from a 3.3 V rail; level buffers translate between them and the 5 V Nano.

**Board:** S, 70 × 100 mm, 2 layers · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_THRM_31856/)

## Connections

Four 3.5 mm screw terminals on the front edge, top to bottom, then the Qwiic
port. The silkscreen marks T+ and T− beside each. Pin 1, the lower pin, is
T+, as on Slice_THRM_31855; on Slice_RLHT pin 1 is T−, so go by the marks
when moving a cable between them.

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J4 | T1+ / T1- | channel 1 (U4): pin 1 T+, pin 2 T− |
| J5 | T2+ / T2- | channel 2 (U5): pin 1 T+, pin 2 T− |
| J6 | T3+ / T3- | channel 3 (U6): pin 1 T+, pin 2 T− |
| J7 | T4+ / T4- | channel 4 (U7): pin 1 T+, pin 2 T− |
| J1 | Qwiic 3.3 V (back silk) | pin 1 GND, pin 2 +3V3, pin 3 SDA, pin 4 SCL |

J2 is the bus socket.

**Use insulated (ungrounded) junctions only**, unless the slice's supply and
the Nano's USB are both isolated from the probe's ground. The MAX31856 holds
T− at 0.735 V through 2 kΩ (its BIAS pin). A grounded probe pulls T− to 0 V,
and the 0.37 mA that then flows in the T− lead makes a type K channel read
about 9 °C low for each ohm of that lead. Expect no fault bit.

**In a tank, a grounded junction or a bare bead joins the water to the Loaf's ground,**
as the probes of AQPH, AQOR, AQEC and AQDO do. Current through the water then upsets
their readings. Use insulated junctions there.

**A shorted pair is not a fault either.** If T+ and T− touch in the cable or
at the terminal, the channel reads the temperature at that point and the line
still ends in `ok`. A `tc` that stays near `cj` while the probe is hot is a
short.

**Swapped T+ and T− are not a fault either.** `tc` then falls as the probe warms.

J1 is a 3.3 V Qwiic port. Its supply pin is on +3V3 (U3), and U10 (PCA9306)
translates between it and the slice's I2C bus (A4/A5 and the bus connector).
R31/R32 pull the Qwiic side up to +3V3; U10's bus side takes its pull-up from
the bus controller. U10's EN and VREF2 are tied and held at +5V through R30
(200k), with C31 (100 pF) on VREF2, so the translator is always on. The
Qwiic device's current comes from U3 (AP2112K-3.3), which also feeds
the four MAX31856s and U8. Keep the total on +3V3 under about 240 mA. U3 is
rated 600 mA, but at 240 mA, dropping 5 V to 3.3 V in SOT-23-5 (184 °C/W)
already takes it to 125 °C at 50 °C ambient.

R33 and R34, 4.7k pull-ups from the BREAD bus to +5V, are fitted DNP. The
bus I2C level is not defined fleet-wide (bread-infra
`spec/slice/slice-interface-1.md`, "Logic levels and pull-ups"). On the
default stack, Loaf_x004 and a Raspberry Pi with no translation on the Loaf,
the Pi's own pull-ups hold the bus at 3.3 V, and a 4.7k pull-up to +5V would
lift the Pi's pins above 3.3 V. Four THRM slices fitted would also sink
3.9 mA at VOL 0.4 V, past the 3 mA limit (TI SCPS113O §9.1.1). Fit R33 and
R34 only on a 5 V stack with no other pull-up.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP_D2 | E-stop input, LOW = stop; bus pin 6 through R35 (1k), the buffer U11 and R39 (1k). R36 (100k) pulls U11's input low, so an open, unplugged or unseated line reads stop; no pull-up on the slice |
| D3 | INT | bus pin 7 |
| D4 | SYNC | bus pin 8 |
| D5 | LED | WS2812B status LED |
| D6 | CS1 | channel 1 chip select |
| D7 | CS2 | channel 2 chip select |
| D8 | CS3 | channel 3 chip select |
| D9 | CS4 | channel 4 chip select |
| D10 | FAULT_SW | selects which FAULT lines U2 passes to A6/A7 |
| D11 | SDI | SPI data to the converters |
| D12 | SDO | SPI data from the selected converter |
| D13 | SCK | SPI clock |
| A0 | DR4 | channel 4 DRDY, active low |
| A1 | DR3 | channel 3 DRDY, active low |
| A2 | DR2 | channel 2 DRDY, active low |
| A3 | DR1 | channel 1 DRDY, active low |
| A4 | I2C_DAT | bus pin 4, and J1 through U10 |
| A5 | I2C_CLK | bus pin 3, and J1 through U10 |
| A6 | FAULT_B34 | FAULT3 with D10 low, FAULT4 with D10 high |
| A7 | FAULT_C12 | FAULT1 with D10 low, FAULT2 with D10 high |

FAULT and DRDY are active low. The four FAULT lines reach the Nano's
analog-only pins A6/A7 through U2 (CD74HC4053): D10 drives S1 and S2
together, so one D10 level selects channels 1 and 3, the other 2 and 4.
FAULT1-4 have 10k pull-ups to 3.3 V, so an idle line reads about 3.3 V on
the 0-5 V ADC and an asserted fault reads near 0 V.

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice / 4-Channel
  Thermocouple (MAX31856) / SLC_THRM_31856 / G3 r1 11-2026".
- Assembly: JLC places the back side only. Solder by hand, front: A1, D1, J2,
  J4-J7 and U2. U2's pin 1 is at the triangle and the "1", at the corner nearest J7.
  Snap the JLC panel's rail off with J1 held, since a break-off tab
  sits in front of its mounting pad next to pin 4 (SCL). Solder D1 after the edge is sanded;
  the other tab reaches it.
- Tested: no bench records, and the firmware has not run on a board. Its
  decoding, channel order and fault handling have host tests against a model
  of the converters (see Use).
- Known issues:
  [#3](https://github.com/feastorg/Slice_THRM_31856/issues/3) (the firmware
  does not answer on the slot I2C yet),
  [#8](https://github.com/feastorg/Slice_THRM_31856/issues/8) (leftovers
  after the core v1 move).

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

### SPI

- Shared SCK (D13), SDI/MOSI (D11), SDO/MISO (D12); one CS per channel.
- SPI mode 1 or 3: the MAX31856 needs CPHA = 1 and accepts either clock
  polarity (data sheet 19-7534 Rev 0, Table 5).
- SCK up to 4 MHz (16 MHz / 4). The MAX31856 allows 5 MHz; the level
  buffers add a few ns each way, so check SDO timing on the bench before
  going faster than 4 MHz.
- D10 is the AVR's hardware SS pin; it is an output here (FAULT_SW), which
  keeps the SPI peripheral in master mode.

### 3.3 V domain and level shifting

The MAX31856s run from +3V3 (U3, AP2112K-3.3). The Nano is 5 V.

- U8 (74LVC245A, on +3V3) passes CS1-4, SCK and SDI from the Nano to the
  converters at 3.3 V. Its inputs accept 5 V.
- U9 (74AHCT245, on +5V) passes SDO and DRDY1-4 back to the Nano. Its TTL
  inputs (VIH 2.0 V) read the 3.3 V outputs with margin.
- R21-R24 hold CS1-4 high while the Nano is in reset, so no converter is
  selected. R25 (10k) holds SDO low when no converter drives it.
- U9 drives the Nano's MISO (D12) at all times: program the Nano over USB,
  not through an ICSP header plugged into the Nano.

### Firmware

A PlatformIO project in `firmware/`. Build it with `pio run` there;
`make -C test/host` runs its host tests, after `pio pkg install`. The
thermocouple type of each channel is set at build time and is K by default, as
is the 60 Hz filter; `platformio.ini` shows the flags for others.

It clocks SPI at 1 MHz and prints one line per channel on serial, 115200 baud,
every 500 ms:

`CH1 tc:25.13 cj:24.50 sr:0x00 pin:0 ok`

`tc` is the linearised temperature and `cj` the cold junction, in °C; `sr` is
the fault register (data sheet, register 0Fh); `pin` is 1 while the converter
pulls its FAULT line low, read through U2. `tc` is `nan` unless the line ends
in `ok`:

| Last word | Means |
| --- | --- |
| `ok` | a new conversion and no fault bit |
| `fault` | `sr` is not 0, for example 0x01 for an open thermocouple |
| `stale` | DRDY is high: no conversion since the last line |
| `starting` | the first 1.85 s after the converter is configured, until its first open-circuit test has run |
| `no-converter` | its configuration does not read back: missing, unpowered or SPI broken; it is configured again every 500 ms |

A 1 s hardware watchdog resets the Nano if the loop hangs. It works with the "New
Bootloader" (optiboot) and with no bootloader. With the old one (ATmegaBOOT) the
Nano may keep resetting before it reaches the firmware, until its power is cycled:
I read that in the bootloader's source and have not tested it.

### Accuracy

Worst case for type K at 500 °C, from the data sheet's limits (19-7534 Rev 0, p. 3-4):

| Source | Chip at 25 °C | Chip at -20 to 85 °C |
| --- | --- | --- |
| Gain and nonlinearity (0.05 % or 0.15 % of 78.125 mV) | ±0.92 °C | ±2.75 °C |
| Offset | ±0.18 °C | ±0.27 °C |
| Cold-junction sensor (±0.7 °C there) | ±0.67 °C | ±0.67 °C |
| Linearisation | ±0.13 °C | ±0.13 °C |
| **Sum** | **±1.9 °C** | **±3.8 °C** |

The probe's own tolerance comes on top.

**The converters are warmer than their terminals, so readings are high,** by an estimated
0.5 to 2.5 °C: more on the lower channels and with a load on the Qwiic port. It is a heat
model's figure, not a measurement. Check each channel in
ice water after 30 minutes in the closed case, with the Qwiic load connected. Then build
with minus the difference, in steps of 1/16 °C: a channel that reads 1.5 °C in ice water
gets -24. `-DCJ_OFFSETS=0,0,-24,-24` sets channels 3 and 4. The range is -128 to 127,
and `cj` shows the corrected value. If an offset is already set, add the new one to it.

### Faults and limits

The converter tests for an open thermocouple once every 16 conversions, so a
wire that breaks later can go unreported for up to about 2 s.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U11 keeps such
a sketch from holding the other Slices at run, but this Slice would no longer see a stop. Do not run
example sketches that use pins 2 to 5: D3, D4 and D5 are INT, SYNC and the status LED.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

The status LED is blue for the first second, then green, or red while the
e-stop (D2) is LOW. The board drives no outputs, so readings go on through a
stop. The firmware does not join the slot I2C bus yet: the CRUMBS contracts
have no thermocouple family, and the board has no address. So a Loaf's controller
cannot read it: the temperatures come over the Nano's USB only.

---
title: "Architecture Overview"
description: "How the MAX31856 thermocouple slice is built: signal path, supplies and bus."
---

Four thermocouples, one converter each, read by an Arduino Nano. The
connectors, the pin map and the limits are in the
[README](https://github.com/feastorg/Slice_THRM_31856#readme).

## Signal path

Terminal (J4-J7), 100 Ω in each lead with 10 nF to GND, 100 nF across the pair,
then a MAX31856 (U4-U7) on the back of the board beside its terminal. The
chip's BIAS pin goes to the T- terminal, ahead of the 100 Ω. The chip measures
the cold junction on its own die and linearises for the type the firmware
sets.

All four converters share SCK, SDI and SDO, with one CS each. U8 (74LVC245A)
takes the Nano's outputs from 5 V to 3.3 V, and U9 (74AHCT245) takes SDO and
the four DRDY lines back to 5 V. The four FAULT lines reach A6 and A7 through
U2 (CD74HC4053).

## Supplies

- +12V from the bus to +5V: U1 (AP63205), for the Nano, U2, U9, U10, U11 and D1.
- +5V to +3V3: U3 (AP2112K-3.3), for the converters, U8 and the Qwiic port.

## Bus

I2C (A4, A5) goes to the bus socket J2 directly and to the Qwiic port J1
through U10 (PCA9306). The bus e-stop line reaches D2 through the buffer U11
(74LVC1G17), so a sketch cannot drive the line. The board drives no outputs, so
a stop only turns the LED red.

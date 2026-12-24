---
title: "Testing Instructions"
description: "Firmware host tests and the first bench checks for the MAX31856 slice."
---

No board has been built, so there are no bench records yet.

## Firmware, without a board

In `firmware/`: `pio run` builds it, and `make -C test/host` runs the host
tests after `pio pkg install`. CI runs both.

## First board

1. Before power: no short from +12V, +5V or +3V3 to GND.
2. On 12 V, read +5V and +3V3.
3. With this Slice alone on the Loaf and nothing on its outputs: USB in, then switch the 12 V on, with
   an oscilloscope on +5V. The peak stays under 5.5 V. This once: normally switch the Loaf on first.
4. Load the firmware and open serial at 115200 baud. With nothing wired, each
   line ends in `fault` with bit 0 of `sr` set (open), after `starting`.
5. Join T+ and T- with a short copper wire at each terminal in turn. That
   channel alone ends in `ok`, with `tc` close to `cj`. This also checks the
   channel order.
6. Fit an insulated probe of the type the firmware is built for. Ice water
   reads about 0 °C and boiling water about 100 °C at sea level. A reading that
   falls as the probe warms means T+ and T- are swapped.
7. After 30 minutes in the closed case, with the Qwiic load connected, read each channel
   in ice water and set `CJ_OFFSETS` from it
   ([README](https://github.com/feastorg/Slice_THRM_31856#accuracy)). Expect the most
   on channels 3 and 4: U6 and U7 sit closest to the Nano, both 16.65 mm away. The
   short of step 5 cannot show this: `tc` follows `cj`.

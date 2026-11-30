# Experiment E5 (E5-clock-period-30ns): HLS clock period 30 ns (not adopted)

Built on: Version 06 (`06-decode-from-message`). **No code change**: only a Bambu option is
different, so this folder has no `design/` or `software/` of its own.
Results: `results/experiments/E5-clock-period-30ns/`.

## What was tried
`HLS_CLOCK_PERIOD=30` (the default is 10): Bambu packs even more work into each cycle.

## Why
As for E4, but further.

## Effect
Average cycles per market data message 186 → 177 (−5%), but the clock slowed to 21.70 MHz (−23%): the logic part of the critical path grew to ~20 ns. Result: 8.16 µs, against 6.95 µs for Version 06.

## How to run it
    sh scripts/build-version.sh versions/06-decode-from-message verify-rtl HLS_CLOCK_PERIOD=30

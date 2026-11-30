# Experiment E4 (E4-clock-period-20ns): HLS clock period 20 ns (not adopted)

Built on: Version 06 (`06-decode-from-message`). **No code change**: only a Bambu option is
different, so this folder has no `design/` or `software/` of its own.
Results: `results/experiments/E4-clock-period-20ns/`.

## What was tried
`HLS_CLOCK_PERIOD=20` (the default is 10): Bambu packs more work into each cycle.

## Why
The real clock period is already about 37 ns, so letting Bambu chain more operations per cycle might cut cycles without slowing the clock.

## Effect
Average cycles per market data message 186 → 178 (−4%), but the clock slowed from 26.76 to 23.74 MHz (−13%): the logic part of the critical path grew from ~6 ns to ~13 ns. Result: 7.50 µs, against 6.95 µs for Version 06.

## How to run it
    sh scripts/build-version.sh versions/06-decode-from-message verify-rtl HLS_CLOCK_PERIOD=20

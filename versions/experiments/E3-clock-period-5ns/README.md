# Experiment E3 (E3-clock-period-5ns): HLS clock period 5 ns (not adopted)

Built on: Version 06 (`06-decode-from-message`). **No code change**: only a Bambu option is
different, so this folder has no `design/` or `software/` of its own.
Results: `results/experiments/E3-clock-period-5ns/`.

## What was tried
`HLS_CLOCK_PERIOD=5` (the default is 10): Bambu schedules each cycle to do less work.

## Why
If each cycle does less, the real clock might run faster, at the cost of more cycles.

## Effect
Average cycles per market data message 186 → 246 (+32%), but the clock did not get faster (26.70 MHz against 26.76 MHz). The critical path is wire delay through the memory-bus multiplexers, which extra pipeline registers don't shorten. Result: 9.21 µs, against 6.95 µs for Version 06.

## How to run it
    sh scripts/build-version.sh versions/06-decode-from-message verify-rtl HLS_CLOCK_PERIOD=5

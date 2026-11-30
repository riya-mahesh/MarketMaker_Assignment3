# Experiment E1 (E1-copy-only-message-bytes): copy only the message's own bytes (not adopted)

Built on: Version 05 (`05-microprice-without-divider`). An alternative to Version 06.
Results: `results/experiments/E1-copy-only-message-bytes/`.

## Why
Version 05 copies all 64 message bytes into a local array on every event,
one bus access per byte. This experiment keeps the copy, but makes it
shorter.

## What changed
- `design/top.cpp`: the input copy loop runs to `size` (the message's real
  length) instead of 64.

## Effect
Average cycles per market data message 280 → 251 (sweep scenario): 8.76 µs at
28.64 MHz. Version 06 drops the copy entirely and was faster, at 186 cycles
and 6.95 µs, so Version 06 was adopted instead.

## How to run it
    sh scripts/build-version.sh versions/experiments/E1-copy-only-message-bytes verify verify-rtl

# 06a-copy-only-message-bytes: Experiment: copy only the message's own bytes (not adopted)

Built on: `05-microprice-without-divider`. Results: `results/experiments/06a-copy-only-message-bytes/`.

## Why
An alternative to version 06: keep the local copy of the message, but copy `size` bytes instead of all 64.

## What changed
- `design/top.cpp`: the input copy loop runs to `size` instead of 64.

## Effect
Average cycles per market data message 280 → 251 (sweep scenario): 8.76 µs at 28.64 MHz. Version 06 (no copy at all) was faster, at 186 cycles / 6.95 µs, so it was adopted instead.

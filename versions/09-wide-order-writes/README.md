# Version 09 (09-wide-order-writes): Write orders 8 bytes per access (the final design)

Built on: Version 08 (`08-wide-message-reads`). Results: `results/09-wide-order-writes/`.

## Why
Each order (13, 25 or 29 bytes) was written one byte per bus access.

## What changed
- `design/top.cpp`: packs each order's bytes into 8-byte words and writes one word per access: a 25-byte order takes 4 writes instead of 25. The last word may carry a few bytes past the order's size, which the caller ignores.
- Identical to `design/` and `software/` at the top of the repository.

## Effect
Cycles per market data message: average 152 → 134, slowest 400 → 304 (sweep scenario). At 27.97 MHz (35.75 ns per cycle), a market data message takes **4.79 µs** on average (10.9 µs for the slowest), and an execution report **3.65 µs**. 36 multipliers, 33% of the logic cells.

## How to run it
    sh scripts/build-version.sh versions/09-wide-order-writes verify verify-rtl

This is the final design: it is the same as `design/` and `software/` at the
top of the repository, so running `make verify`, `make verify-rtl` or
`make timing` at the top level builds exactly this version.

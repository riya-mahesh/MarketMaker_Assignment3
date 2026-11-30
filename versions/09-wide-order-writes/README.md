# 09-wide-order-writes: Write orders 8 bytes per access (the final design)

Built on: `08-wide-message-reads`. Results: `results/09-wide-order-writes/`.

## Why
Each order (13, 25 or 29 bytes) was written one byte per bus access.

## What changed
- `design/top.cpp`: packs each order's bytes into 8-byte words and writes one word per access: a 25-byte order takes 4 writes instead of 25. The last word may carry a few bytes past the order's size, which the caller ignores.
- Identical to `design/` and `software/` at the top of the repository.

## Effect
Market data 152 → 134 cycles, worst case 400 → 304 (sweep). At 27.97 MHz (35.75 ns): market data **4.79 µs** (worst 10.9 µs), execution reports **3.65 µs**. 36 multipliers, 33% of the logic cells.

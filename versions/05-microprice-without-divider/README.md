# Version 05 (05-microprice-without-divider): Microprice with one small multiply and no divider

Built on: Version 04 (`04-write-only-sent-orders`). Results: `results/05-microprice-without-divider/`.

## Why
The microprice `(bid x ask_size + ask x bid_size) / (bid_size + ask_size)` needed two 64 x 64 multiplies and a 64-bit divider (`__divdi3`), most of the remaining multipliers. Algebraically it equals `bid + (ask - bid) x bid_size / total`, and since `bid` is an integer and the second term is non-negative, flooring gives the identical result.

## What changed
- `design/app/strategy/pricing.h`, `CalcMicroprice`:
  - one 32 x 64 multiply (the spread is below $110, so it fits in 32 bits);
  - the quotient is below the spread, below 2^21, so the division is a **21-step shift-and-subtract loop** (binary long division) that uses no multipliers.
- Checked against the original formula on 20 million random books: no mismatches.

## Effect
**154 → 35 multipliers (22%)**, logic 40%. **First version that fits and routes**: 27.08 MHz (36.93 ns). A market data message takes 280 cycles on average = **10.3 µs**.

## How to run it
    sh scripts/build-version.sh versions/05-microprice-without-divider verify verify-rtl

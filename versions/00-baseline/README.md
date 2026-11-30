# Version 00 (00-baseline): The starting point (the handout, unchanged)

Built on: none (this is the handout). Results: `results/00-baseline/`.

## Why
Assignment 1's market maker, ported to C++14 only as far as Bambu needs. Nothing is optimized for hardware.

## What changed
- The cold path (volatility with `double`, `std::log`, `std::sqrt`; the credit; the loss limit) runs in hardware as soft-float logic.
- All arithmetic is 64-bit, including divisions by the tick size and the microprice division.
- `top.cpp` copies all 64 message bytes in, and all 4 x 64 order bytes out, one byte per memory access, on every event.

## Effect
Does not fit: needs **313 of 156 multipliers**, 86% of the logic cells, 58% of the block RAM. A market data message takes about 1,060 cycles on average to process.

## How to run it
    sh scripts/build-version.sh versions/00-baseline verify verify-rtl

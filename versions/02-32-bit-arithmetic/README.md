# Version 02 (02-32-bit-arithmetic): Use 32-bit arithmetic where values fit

Built on: Version 01 (`01-cold-path-in-software`). Results: `results/02-32-bit-arithmetic/`.

## Why
An ECP5 multiplier is 18 x 18 bits, so a 64 x 64 multiply needs about 16 of them and a 32 x 32 one about 4. Division by a constant (such as the tick size) compiles to a multiply too. Where a value provably fits in 32 bits, the arithmetic is now 32-bit.

## What changed
- `design/app/market_data/book.cpp`: the price-to-ladder-index division (`price / kTickSize`) and its inverse are 32-bit unsigned: book prices are below $110 (1,100,000), well inside 32 bits.
- `design/app/strategy/pricing.h`: `RoundToTick` is 32-bit signed (fair value ± credit is far inside ±2^31; it stays signed because it could be negative).
- `design/app/execution/orders.cpp`: a fill's notional is a 32 x 32 → 64-bit multiply (fill price fits in 32 bits, shares are 32-bit), and one multiply instead of two.

## Effect
**212 → 154 of 156 multipliers.** It places, but the router cannot finish: at 98% of the multipliers, the wiring around them is too congested (see `results/routing-stall.md`).

## How to run it
    sh scripts/build-version.sh versions/02-32-bit-arithmetic verify verify-rtl

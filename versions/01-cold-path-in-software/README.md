# Version 01 (01-cold-path-in-software): Move the cold path to software

Built on: Version 00 (`00-baseline`). Results: `results/01-cold-path-in-software/`.

## Why
The volatility estimate, the credit and the loss-limit check now run on the CPU, in `software/cold_path.cpp`, as the assignment allows. On each timer tick the hardware receives `credit` and `halt` and just stores them.

## What changed
- `software/cold_path.h`, `software/cold_path.cpp`: the timer-tick logic from assignment 1 (sampled mid, EWMA variance, credit, loss limit), with the same constants and the same order of floating-point operations, so the credit is bit-for-bit the same.
- `design/app/market_maker.h/.cpp`: `OnTimer(now, credit, halt)` stores the credit (it starts at the minimum credit, as before the first tick) and latches the halt. The volatility estimator and sampled mid are gone from the hardware.
- `design/top.cpp`: passes `credit` and `halt` to `OnTimer`.

## Effect
Removes all soft-float hardware (`double` multiply, `log`, `sqrt`): **313 → 212 multipliers**, logic 86% → 59%. Still does not fit.

## How to run it
    sh scripts/build-version.sh versions/01-cold-path-in-software verify verify-rtl

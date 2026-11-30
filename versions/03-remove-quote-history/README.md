# Version 03 (03-remove-quote-history): Remove the quote history and reconciliation

Built on: Version 02 (`02-32-bit-arithmetic`). Results: `results/03-remove-quote-history/`.

## Why
Assignment 1 recorded every quote in a history table and "reconciled" it on each timer tick. Its only output was a note in the decision log, which does nothing in hardware, so it never changed an order.

## What changed
- `design/app/execution/orders.h/.cpp`: `QuoteRecord`, `QuoteHistory` and the `push_back` in `SendQuote` removed.
- `design/app/market_maker.h/.cpp`: `Reconcile` (which used a 64-bit `% 100`) removed from `OnTimer`.

## Effect
Frees 8 block RAMs (108 → 100) and ~1,150 logic cells, and the first event drops from 36,843 to 28,105 cycles (no table to clear at start-up). Multipliers unchanged (154), so routing still stalls.

## How to run it
    sh scripts/build-version.sh versions/03-remove-quote-history verify verify-rtl

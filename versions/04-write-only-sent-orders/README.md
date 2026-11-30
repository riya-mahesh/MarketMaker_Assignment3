# Version 04 (04-write-only-sent-orders): Write out only the orders that were sent

Built on: Version 03 (`03-remove-quote-history`). Results: `results/04-write-only-sent-orders/`.

## Why
Every pointer argument of the top-level function is a memory interface: each byte written to `orders` is a separate bus access (about 2 cycles). The handout wrote all 4 order slots x 64 bytes (256 writes) on every event, even when no order was sent.

## What changed
- `design/top.cpp`: writes only `session.sent_count` orders, and only `size` bytes of each (13, 25 or 29). This is safe because the caller zeroes the outputs before each call and reads only the first `*order_count` orders, each `order_sizes[i]` bytes long.

## Effect
**Average cycles per market data message: 1,024 (Version 03) → 282** (sweep scenario); timer ticks 904 → 125. Also ~3,700 fewer logic cells. Multipliers unchanged (154), so routing still stalls.

## How to run it
    sh scripts/build-version.sh versions/04-write-only-sent-orders verify verify-rtl

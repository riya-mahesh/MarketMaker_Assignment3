# Version 07 (07-encode-orders-in-place): Encode orders in place

Built on: Version 06 (`06-decode-from-message`). Results: `results/07-encode-orders-in-place/`.

## Why
Sending an order built a new `Packet` (its `data{}` zero-fills all 64 bytes), wrote the fields, returned it, and copied all 65 bytes into `sent[]`.

## What changed
- `design/sim/messages/wire.h`, `wire_fields.h`: `Encode(msg, packet)` writes the fields into a packet it is given, instead of returning a new one.
- `design/sim/runtime/simulator.h`: `OrderEntrySession` encodes straight into the next free slot of `sent[]`. Nothing reads a packet past its size, so leftover bytes from an earlier, longer order are harmless.

## Effect
Fewer cycles on events that send orders. Cycles per market data message: slowest 484 → 414, average 186 → 172 (sweep scenario). ~8,600 fewer logic cells.

## How to run it
    sh scripts/build-version.sh versions/07-encode-orders-in-place verify verify-rtl

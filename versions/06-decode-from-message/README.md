# 06-decode-from-message: Decode fields straight from the message

Built on: `05-microprice-without-divider`. Results: `results/06-decode-from-message/`.

## Why
`top.cpp` copied all 64 message bytes into a local array (64 bus reads plus 64 local writes), then the decoders read the fields from that copy.

## What changed
- `design/top.cpp`: the `sim::Bytes` view points at `message` itself, so each byte a decoder needs is read once, straight from the bus, and bytes no field uses are never read. The local copy is gone.
- (`versions/experiments/06a-copy-only-message-bytes` tried the smaller change of copying only `size` bytes; it was slower.)

## Effect
Market data 280 → 186 cycles, execution reports 217 → 124 (sweep). At 26.76 MHz: market data **6.95 µs** (was 10.3), execution reports 4.63 µs.

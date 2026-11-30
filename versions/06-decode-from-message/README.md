# Version 06 (06-decode-from-message): Decode fields straight from the message

Built on: Version 05 (`05-microprice-without-divider`). Results: `results/06-decode-from-message/`.

## Why
`top.cpp` copied all 64 message bytes into a local array (64 bus reads plus 64 local writes), then the decoders read the fields from that copy.

## What changed
- `design/top.cpp`: the `sim::Bytes` view points at `message` itself, so each byte a decoder needs is read once, straight from the bus, and bytes no field uses are never read. The local copy is gone.
- (Experiment E1, `versions/experiments/E1-copy-only-message-bytes`, tried the smaller change of copying only `size` bytes; it was slower.)

## Effect
Average cycles per market data message 280 → 186, per execution report 217 → 124 (sweep scenario). At 26.76 MHz, the average market data message takes **6.95 µs** (was 10.3 µs), and an execution report 4.63 µs.

## How to run it
    sh scripts/build-version.sh versions/06-decode-from-message verify verify-rtl

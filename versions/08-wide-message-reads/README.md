# 08-wide-message-reads: Read the message 8 bytes per access

Built on: `07-encode-orders-in-place`. Results: `results/08-wide-message-reads/`.

## Why
The memory bus is 64 bits wide, but every read fetched one byte. No decoder reads past byte 54 of a message, so seven 8-byte words hold every field.

## What changed
- `design/top.cpp`: reads `message` as seven `uint64_t` words (the testbench places it 64-byte aligned; the word type is declared `may_alias`), keeps them in registers, and the decoders pick each field out by its byte offset.

## Effect
Market data 172 → 152 cycles (sweep). At 27.60 MHz: **5.51 µs**.

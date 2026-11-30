# Experiment E2 (E2-two-memory-channels): two memory channels (not adopted)

Built on: Version 06 (`06-decode-from-message`). **No code change**: only a Bambu option is
different, so this folder has no `design/` or `software/` of its own.
Results: `results/experiments/E2-two-memory-channels/`.

## What was tried
`BAMBU_FLAGS=--channels-number=2`: lets the design make two memory accesses at once, instead of one.

## Why
Most of the cycles are memory accesses made one at a time, so two accesses at once could have saved many of them.

## Effect
Bambu refuses to build it: `error -> the number of channels cannot be specified for MEM_ACC_11`. The assignment requires `--channels-type=MEM_ACC_11`, so this option is not available.

## How to run it
    sh scripts/build-version.sh versions/06-decode-from-message verify-rtl BAMBU_FLAGS=--channels-number=2

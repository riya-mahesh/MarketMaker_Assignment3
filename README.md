# HLS Market Maker on an ECP5 FPGA (Assignment 3)

## Running the final design (for grading)

The top-level `design/` and `software/` folders are the **final design**
(Version 09). The handout's `Makefile` is unchanged and uses its default
options, so the standard commands build and check exactly this design.

Requirements (from the assignment's design document): an **x86-64 Linux**
machine for Bambu, `make`, `curl`, a C++20 compiler, about 6 GB of disk for
`tools/`, and about 2 GB of memory for `make timing`.

**Step 1: go to the project folder** (the folder this README is in).
```sh
cd MarketMaker_Assignment3
```

**Step 2: install the tools** (once; downloads Bambu and the OSS CAD Suite into `tools/`).
```sh
make tools
```

**Step 3: check the C++ design** (seconds).
```sh
make verify
```
Expected: `PASS` for all 7 scenarios (`basic`, `empty_side`, `gap`, `loss`,
`position`, `quiet`, `sweep`).

**Step 4: compile to Verilog and check it** (a few minutes).
```sh
make verify-rtl
```
Expected: `PASS` for all 7 scenarios, and cycle counts per kind of event. For
`sweep`: market data mean 134 / max 304 cycles, execution report mean 102.

**Step 5: synthesize, place and route for the ECP5** (about 10-30 minutes).
```sh
make timing
```
Expected: the design fits, using 36 of 156 multipliers, about 33% of the
logic cells and 100 of 208 block RAMs, with a maximum clock of about 28 MHz.
(27.97 MHz was measured for this design.) The clock varies by a few percent
between machines: Version 05 gave 27.08 MHz on one machine and 28.87 MHz on
another.

Latency is cycles x clock period: 134 cycles x 35.75 ns = **4.79 µs** per
market data message on average.

A market maker written in C++, compiled to Verilog by the
[Bambu](https://panda.dei.polimi.it/) high-level synthesis (HLS) tool, and
built for a Lattice ECP5 (LFE5U-85F) FPGA.

The assignment starts from code that works but was never optimized for
hardware. It needs about twice as many multipliers as the chip has, and it
takes 1,063 clock cycles on average per market data message (sweep scenario). The task has two
parts:

1. make the design **fit** on the chip;
2. reduce its **message-processing latency**.

Every change must leave the orders exactly as they were, so `make verify`
(the C++) and `make verify-rtl` (the generated Verilog) must both still pass.

## Running earlier versions and experiments

To run an **earlier version** or an **experiment** instead of the final
design, use `scripts/build-version.sh`. It copies the repository to a scratch
folder, puts that version's `design/` and `software/` in place, and runs
`make` there, so the final design is never touched:

```sh
sh scripts/build-version.sh versions/05-microprice-without-divider verify verify-rtl
sh scripts/build-version.sh versions/experiments/E1-copy-only-message-bytes verify-rtl
```

Every version's and experiment's README ends with the exact command to run it.

## What "latency" means here

The chip handles one **event** at a time. There are three kinds:

- a **market data message**: an update from the exchange's public feed,
  such as a new order added to the book or a trade;
- an **execution report**: the exchange's reply about one of our own orders
  (accepted, filled, canceled, ...);
- a **timer tick**: a periodic event that feeds in the credit from the
  software.

For each event, the chip reads the message, updates its state, and writes out
any orders it decides to send. The **message-processing latency** is how long
that takes, from start to done:

> **latency = clock cycles taken x length of one clock cycle (the clock period)**

The assignment's hot path is **market data messages and execution reports**.
`make verify-rtl` counts the cycles for every event in a scenario, and for
each kind it reports:

- **average**: the mean over all events of that kind;
- **slowest**: the worst single event. That is usually one where the chip
  also sends orders, so it has more to write out.

## Results at a glance

| | Starting design (Version 00) | Final design (Version 09) |
|---|---|---|
| Fits on the chip? | **No**: needs 313 of 156 multipliers | **Yes**: 36 of 156 multipliers |
| Logic cells (LUTs) | 72,057 (86%) | 27,908 (33%) |
| Block RAM | 122 of 208 | 100 of 208 |
| Clock | n/a (doesn't fit) | 27.97 MHz, so one cycle = 35.75 ns |
| **Time to process one market data message**: average / slowest | 1,063 / 1,245 cycles (no time in µs: doesn't fit) | 134 / 304 cycles = **4.79 µs / 10.9 µs** |
| **Time to process one execution report**: average | 1,029 cycles | 102 cycles = **3.65 µs** |

(Cycle counts are from the `sweep` scenario. How they were measured is
explained [below](#how-the-numbers-were-measured).)

## Repository layout

```
.
├── design/        Final hardware design (C++ that Bambu compiles) = Version 09
├── software/      Final software cold path (C++ that runs on the CPU) = Version 09
├── versions/      Every step of the work, as design/ + software/ snapshots
│   ├── 00-baseline/ … 09-wide-order-writes/   Versions 00-09, in order; each has a README.md
│   └── experiments/
│       └── E1-… … E5-…                        Experiments E1-E5, not adopted; each has a README.md
├── results/       Measurements, one folder per version and experiment (same names as versions/)
│   └── routing-stall.md                       Why Versions 02-04 place but can't be routed
├── scripts/build-version.sh                   Builds any version or experiment
├── Makefile       Build, check and measure (handout, unchanged)
├── sim/  testbench/  timing/                  Simulator, testbench, timing report (handout, unchanged)
└── docs/          The assignment, the design document and the write-up template
```

Only `design/` (apart from `design/top.h`) and `software/` differ from the
handout, as the assignment requires. `versions/`, `results/`, `scripts/` and
this README are added documentation.

## Naming

- **Version 00-09** (`versions/00-…` to `versions/09-…`) are the steps that
  were kept. Each one builds on the one before it: Version N = Version N-1
  plus one change. Version 00 is the handout, and Version 09 is the final
  design.
- **Experiment E1-E5** (`versions/experiments/E1-…` to `E5-…`) were tried
  and not adopted. Each one says which version it was built on.
- `results/` uses the same folder names, for example
  `results/06-decode-from-message/` and
  `results/experiments/E3-clock-period-5ns/`.

## Versions 00-09

To see the exact code a version changed, compare its folder with the previous
one, for example
`diff -ru versions/04-write-only-sent-orders versions/05-microprice-without-divider`.

**Part 1: making it fit (Versions 00 → 05).** The multipliers were the
problem.

| Version | Change | Multipliers (of 156) | Logic cells | Block RAM | Fits? |
|---|---|---|---|---|---|
| [00-baseline](versions/00-baseline) | The handout, unchanged | 313 | 72,057 (86%) | 122 | No: placement fails |
| [01-cold-path-in-software](versions/01-cold-path-in-software) | Volatility, credit and loss limit move to `software/`; no more soft-float hardware | 212 | 49,509 (59%) | 108 | No: placement fails |
| [02-32-bit-arithmetic](versions/02-32-bit-arithmetic) | 32-bit math where values fit (tick index, rounding, fill notional) | 154 | 44,292 (52%) | 108 | No: places, but [routing stalls](results/routing-stall.md) |
| [03-remove-quote-history](versions/03-remove-quote-history) | Remove the quote history and reconciliation, which never changed an order | 154 | 43,135 (51%) | 100 | No: routing stalls |
| [04-write-only-sent-orders](versions/04-write-only-sent-orders) | Write out only the orders sent, and only their bytes | 154 | 39,467 (47%) | 100 | No: routing stalls |
| [05-microprice-without-divider](versions/05-microprice-without-divider) | Microprice with one 32 x 64 multiply and a 21-step shift-subtract divide | **35** | 33,923 (40%) | 100 | **Yes** |

**Part 2: cutting latency (Versions 04 → 09).** The main cost was moving
bytes over the memory bus, one byte per access.

Columns: cycles to process one **market data message** (average / slowest),
cycles to process one **execution report** (average), the clock speed from
place and route, and the resulting **time per market data message**
(average / slowest).

| Version | Change | Market data: cycles (avg / slowest) | Execution report: cycles (avg) | Clock | **Market data: time (avg / slowest)** |
|---|---|---|---|---|---|
| [03-remove-quote-history](versions/03-remove-quote-history) | (for comparison) | 1,024 / 1,173 | 991 | doesn't route | – |
| [04-write-only-sent-orders](versions/04-write-only-sent-orders) | Write only the sent orders' bytes (was 256 writes per event) | 282 / 580 | 219 | doesn't route | – |
| [05-microprice-without-divider](versions/05-microprice-without-divider) | (the fit fix, see Part 1) | 280 / 579 | 217 | 27.08 MHz | 10.34 / 21.38 µs |
| [06-decode-from-message](versions/06-decode-from-message) | Decoders read fields straight from the message; no 64-byte copy | 186 / 484 | 124 | 26.76 MHz | 6.95 / 18.09 µs |
| [07-encode-orders-in-place](versions/07-encode-orders-in-place) | Orders encoded straight into their slot; no zero-fill or copy | 172 / 414 | 121 | 25.15 MHz | 6.84 / 16.46 µs |
| [08-wide-message-reads](versions/08-wide-message-reads) | Read the message 8 bytes per bus access (7 reads instead of ~40) | 152 / 400 | 105 | 27.60 MHz | 5.51 / 14.49 µs |
| [09-wide-order-writes](versions/09-wide-order-writes) | Write orders 8 bytes per bus access (4 writes instead of 25) | **134 / 304** | **102** | 27.97 MHz | **4.79 / 10.87 µs** |

Latency = cycles x clock period. For example, Version 09: 134 cycles x
35.75 ns = 4.79 µs.

## Experiments E1-E5 (not adopted)

The "Result" column gives the market data cycles (average / slowest), the
clock, and the average time per market data message.

| Experiment | Built on | What was tried | Result | Why not adopted |
|---|---|---|---|---|
| [E1-copy-only-message-bytes](versions/experiments/E1-copy-only-message-bytes) | Version 05 | Copy only `size` message bytes, instead of 64 (code change) | 251 / 548 cycles, 28.64 MHz, **8.76 µs** | Version 06 (no copy at all) is faster: 6.95 µs |
| [E2-two-memory-channels](versions/experiments/E2-two-memory-channels) | Version 06 | `BAMBU_FLAGS=--channels-number=2`: two memory accesses at once | Bambu refuses: "the number of channels cannot be specified for MEM_ACC_11" | The assignment requires `--channels-type=MEM_ACC_11` |
| [E3-clock-period-5ns](versions/experiments/E3-clock-period-5ns) | Version 06 | `HLS_CLOCK_PERIOD=5` (default 10) | 246 / 588 cycles, 26.70 MHz, **9.21 µs** | 32% more cycles, and the clock didn't get faster |
| [E4-clock-period-20ns](versions/experiments/E4-clock-period-20ns) | Version 06 | `HLS_CLOCK_PERIOD=20` | 178 / 471 cycles, 23.74 MHz, **7.50 µs** | 4% fewer cycles, but a 13% slower clock |
| [E5-clock-period-30ns](versions/experiments/E5-clock-period-30ns) | Version 06 | `HLS_CLOCK_PERIOD=30` | 177 / 470 cycles, 21.70 MHz, **8.16 µs** | 5% fewer cycles, but a 23% slower clock |

E2-E5 change only a Bambu option, not the code, so their folders hold just a
README with the command to run them on Version 06.

Why the clock-period experiments (E3-E5) lost: in this design, about 80% of
the critical path is wire delay through the memory-bus multiplexers.
- A **shorter** HLS period (E3) adds pipeline registers. Those don't shorten
  those wires, so the result is just more cycles.
- A **longer** period (E4, E5) lets Bambu chain more logic into each cycle.
  The logic part of the critical path then grows from ~6 ns to ~13-20 ns,
  which slows the clock more than the cycles saved.

So the final design (Version 09) uses Bambu's default options, and a plain
`make` builds it correctly.

## How the numbers were measured

- **Cycles:** from `make verify-rtl`, which simulates the generated Verilog
  and reports the average and slowest cycles for each kind of event, per
  scenario.
  - The tables use the `sweep` scenario, the one scenario with numbers for
    every version.
  - The full logs, with all 7 scenarios, are in
    `results/<version>/verify-rtl.txt`.
  - Every version passed all 7 scenarios in both `make verify` and
    `make verify-rtl`.
- **Clock and resources:** from the `make timing` flow: Yosys synthesis, then
  nextpnr place and route for the LFE5U-85F, speed grade 6, CABGA381, with
  the same tool versions and flags as the Makefile.
  - Results are in `results/<version>/timing-report.txt`.
  - For Versions 02-04, routing never finished. Their resource counts are
    from placement (`placement-utilisation.txt`), and
    [results/routing-stall.md](results/routing-stall.md) shows the routing
    progress.
  - For Versions 00 and 01, placement itself fails, because there aren't
    enough multipliers.
- **Noise:** place and route varies slightly from run to run and from machine
  to machine. Version 05 gave 27.08 MHz on one machine and 28.87 MHz on
  another, so clock differences under about 6% aren't meaningful.
- **Latency:** cycles x minimum clock period, as the design document defines
  it.

# Why versions 02, 03 and 04 don't count as fitting

Versions 02, 03 and 04 use 154 of the ECP5's 156 multipliers. nextpnr places
them, but its router can't finish. With 98% of the multipliers in use, many
connections compete for the few wires around the multiplier blocks, and the
router keeps tearing up routes and retrying them.

The three were placed and routed side by side, with the same Yosys and
nextpnr flags as `make timing`, and stopped after about 80 minutes of routing.

## Connections ("arcs") left to route

| Minutes into routing | 02 (of 175,716) | 03 (of 171,649) | 04 (of 157,131) |
|---|---|---|---|
| ~12 | 156,622 | 151,390 | 143,138 |
| ~26 | 147,070 | 147,106 | 141,139 |
| ~33 | 145,296 | 146,291 | 140,788 |
| ~77 | 138,294 | 142,869 | 137,462 |

- After about 77 minutes, only 21%, 17% and 13% of the connections were
  routed.
- Progress had slowed to about 75-160 connections a minute, and it was
  still slowing. Each batch of 1,000 router iterations took 20-60 s, against
  1-10 s at the start.
- At that pace each would take 14-30 hours or more to finish, if it finished
  at all.
- By contrast, version 05 (35 of 156 multipliers) routes all of its
  134,745 connections in a few minutes, at well under a second per 1,000
  iterations.

The routing on the build server had stalled the same way for version 02,
which is how this was first noticed.

The placement-time resource counts are in
`results/0{2,3,4}-*/placement-utilisation.txt`.

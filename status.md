# Status: wing orbits, worst case (W 102 from 2026-12-03; 104 11-30)

Details and numbers are in journal.md (entries 11-28 and 11-29). Open work is in TODO.md, section W.

## Certified
- **W = 107 per orbit** (5 parity + 102), relative to the outer frame (+ 4 once + final 3x3x3).
  - Pair lines: `repo/certificate/wing/relpairs.txt`, checked by `tools/wingpaircheck.cpp`.
  - Single 3-cycles: `repo/certificate/wing/relcycles.txt` (worst 9 each).
  - The earlier W 113 (single 3-cycles) is superseded.

## Model (single orbit, relative to the frame)
- State p is a permutation of the 24 wings in line coordinates. A line with relative effect R
  and outer turns G maps p to G(R p)G^-1.
- need = (24 - #odd cycles)/2. Each 3-cycle step lowers need by at most 1. Need 12 is the worst.
- Every line has the form h·S·C·S^-1: h = 0-2 outer setup turns, S = one slice turn, C = 3-5
  outer turns. Relative cost = |h| + 2 + |C|; the full commutator is 2·rel - 2.
- Costs of 3-cycles (exact rule):
  - three edges: 5 (864), 6 (2480), 7 (176);
  - partner type (two wings p1, p2 of edge E, third wing x on edge X; cycle p1 -> p2 -> x):
    - X adjacent to E: 9;
    - X skew to E: 8;
    - X parallel to E: 7 if x is level with p1, 8 if level with p2.
- Whether X is adjacent depends on the frame. Frame drift is what turns 9s into 7s.
- Partner pairs are invariant under outer turns. That gives the frame-free lower bound
  h = 5·need + 2·krel (krel = fewest partner steps in any lowering sequence).

## Proved (exhaustive relneed searches)
| need | cheapest lowering step at most | how |
|---|---|---|
| 12 | 7 (attained by all-12-flipped) | THR 8 none, 41.7G nodes |
| 11 | 7 | THR 8 none (t8_11_0..3, 4 split parts, 12-01) |
| 10 | 7 | THR 8 none (t8_10_0..3, 4 split parts, ~62e9 nodes and ~66 h each, 12-03) |
| 9 | 8 | THR 9 none (t9_9_0..9, 10 split parts, all finished; recorded 11-30) |
| any | 9 | relcycles worst 9 |

- Alone (no pairs): 7 + 3·8 + 8·9 = 103 for one orbit. With the pair rule (9-move steps only at need <= 8,
  shared at 8.5): 7 + 3·8 + 8·8.5 = 99, so **W = 104** (5 parity + 99) + 8 once (4 + the last orbit's 8 x 0.5).
  With need 10-11 at 7 (12-01, 12-03): 7 + 7 + 7 + 8 + 8·8.5 = 97, **W = 102** (in upperbound5.md from 12-03; 104 from 11-30) (the 102 in onion's README is the 107 method without the 5 parity).
- Lower bound: all 12 edges flipped needs exactly **84** (twelve 7s). So the 3-cycle method
  can never beat 84 per orbit (+5).

## Evidence that 84 is the true worst case (not a proof)
- About 3.6e8 random even permutations: all ≤ 84 by greedy (with an early stop from the
  per-level bounds). Branch and bound was never needed.
- Hill climbs: 2,020 hard need-12 states, all ≤ 83 except all-flipped (84). 12,480 hard need-11
  states, all ≤ 77.
- Greedy breakers: 54 states with greedy 85-89, all solvable in ≤ 84.
  - Fallback = capped branch and bound (under 1 s each).
  - Saved in `/var/tmp/orbitsolve/hard/` (hard12.txt, hard11.txt, h12u.txt, h11u.txt).
- Simplified cost models on the hard states:
  - 5 counted as 6: still ≤ 84.
  - 5→6 and 8→9: ≤ 84.
  - 5→6 and 7→8: ≤ 96 (all-flipped is the only 96).
- Frame-free proof covers most states: a lowering sequence with k partner steps costs
  ≤ 7·need + 2k.
  - Need ≤ 9: always covered.
  - Need 10-11: covered in every sample.
  - Need 12: 97.5% covered (kbudget 200000; the rest ran out of budget, none disproved).
  - The rest, the only part that needs geometry, is ≤ 0.4% of all even permutations.

## Triples (not certified)
- Worst triple of 9-cycles = 25, giving W 105 per orbit + 12 once.
- The earlier "24 / W 101" was a conjugation bug and is withdrawn.

## Where the bound work stopped
- **Route to 95/96 per orbit** (the user's fallback if 84 is too hard):
  - If any first step costs ≤ 7, two steps cost ≤ 16.
  - So a two-step pair can fail only at a state where every step costs ≥ 8; such a state must
    then pass with 8 + (≤ 8) or 9 + (≤ 7).
  - Six pairs from need 12 give 96; with c(12) ≤ 7 and c(11) ≤ 8 it is 95.
  - The searches for states where every step costs ≥ 8 at need 11 and need 10 ran about 9 h
    and found none, but did not finish. They were stopped because the machine was needed.
    Logs: `/var/tmp/orbitsolve/relneed/t8_1[01]_*.log`.
- THR 9 need 9 (t9_9_*.log) finished: none (all 10 parts).

## Not preserving centres (idea, not started)
- Slice turns then need not be undone. All orbits share the frame, so only one orbit can stop
  at pairing (6.3e11 states, BFS-able). Every other orbit must be solved exactly: 24! states.
- Counting lower bound is about 17 per orbit, far below 107.
- An upper bound needs a two-phase split with a subgroup H of about 1e12 elements whose phases
  are both BFS-able. H is not chosen yet.

## Code (devtools, uncommitted as of 2026-11-29)
- `relexact.cpp`: exact / capped single-orbit solver, greedy, climbs, --verify, --kfrac, --remap
  cost models, --capfile, --compare.
- `relneed.cpp`: DFS over cycle structures for "every step ≥ THR" states (--first, --split).
- `relclasses.cpp`: counts of partner-graph classes by need.
- `relpair.cpp`: --tout, conjugation fix, --m1max.
- Binaries: `/var/tmp/orbitsolve/bin/` (relexact8 is the latest, relneed_s).

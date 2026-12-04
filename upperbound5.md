# Upper bounds for solving the centres

Current results only, brief.  How it works: methods.md.  twsearch notes: twsearch.md.  Everything as it
happened (runs, approaches tried and dropped, old versions of these files): journal.md.

Metric: single-layer turn metric (every turn of one layer, quarter or half, counts 1).  Centres first, one
orbit (or chiral pair of oblique orbits) at a time, then corners (and midges on odd n), then wings.  An
algorithm for one orbit keeps the other centre orbits as the order requires; edges and corners may be
scrambled.  Same-coloured centre pieces are interchangeable.

## Constants

| constant | value | status |
|---|---|---|
| P, oblique chiral pair | **79** = 1ud 16 + 2ud 18 + 3ax 23 + 4op 22 (plain sum) | certified 2026-11-24: ~/orbitsolve-certsafe/obl23pair-axis-2026-11-24 (and -small; copies on armory ~/certsafe); was 80 |
| P with boundary passes | **69** = UD 31 + AX 38 | checked (dry run): UD 31 gpubound PASS (2.21e14 colourings, 0 not solved, 11-13 01:01), AX 38 gpuaxbcheck PASS (1.47e14 positions, 0 not solved, 11-08 23:52); evidence ~/orbitsolve-certsafe/obl23pair-P69-evidence-2026-11-13 (UD 31) and -P71-evidence-2026-11-08 (AX 38); boundary certificates at home |
| D, diagonal | 44 = 10 + 16 + 18 | certified (cert/diag/centres-first) |
| M, mid (odd n) | 39 = 18 + 21 | certified (cert/mid/centres-first) |
| W, wing orbit keeping centres | **102** + 8 once (+ final 3x3x3 20) | 12-03: the 107 method (relative 3-cycles, pair lines when every orbit needs a 9; repo certificate/wing/relcycles.txt + relpairs.txt, wing3check --relative, wingpaircheck) with need-dependent step costs proved by exhaustive relneed searches (a lowering 3-cycle of <= 7 at need 10-12, <= 8 at need 9): 5 + 3 x 7 + 8 + 8 x 8.5 (104 on 11-30); polynomials use it.  Earlier: 107 + 10 (11-28), 113 + 4 (relative 3-cycles), 149 + 4 (pure 3-cycles, corners kept; certsolve --purewings), 162 = 32 + 32 + 40 + 58 (staged, cert/wing/centres-kept) |
| corners (even n) / corners + midges (odd n) | 11 / 20 | proved (full BFS / God's number) |

With k = (n-2)/2 (even) or (n-3)/2 (odd): k(k-1)/2 oblique pairs, k diagonal orbits, k mid orbits (odd n),
k wing orbits.

## Polynomials

| P | status | whole cube, even n | whole cube, odd n | centres only, even n | centres only, odd n | n = 6, 7, 8 (whole) |
|---|---|---|---|---|---|---|
| 80 | certified (previous) | (80 n^2 + 104 n - 304) / 8 | (80 n^2 + 100 n - 796) / 8 | (80 n^2 - 304 n + 288) / 8 | (80 n^2 - 308 n + 204) / 8 | 400, 478, 706 |
| **79** | **certified** | (79 n^2 + 110 n - 312) / 8 | (79 n^2 + 108 n - 811) / 8 | (79 n^2 - 298 n + 280) / 8 | (79 n^2 - 300 n + 189) / 8 | 399, 477, 703 |
| 77 | checked (UD 35 + AX 42) | (77 n^2 + 122 n - 328) / 8 | (77 n^2 + 124 n - 841) / 8 | (77 n^2 - 286 n + 264) / 8 | (77 n^2 - 284 n + 159) / 8 | 397, 475, 697 |
| 76 | checked (34 + 42) | (76 n^2 + 128 n - 336) / 8 | (76 n^2 + 132 n - 856) / 8 | (76 n^2 - 280 n + 256) / 8 | (76 n^2 - 276 n + 144) / 8 | 396, 474, 694 |
| 75 | checked (34 + 41) | (75 n^2 + 134 n - 344) / 8 | (75 n^2 + 140 n - 871) / 8 | (75 n^2 - 274 n + 248) / 8 | (75 n^2 - 268 n + 129) / 8 | 395, 473, 691 |
| 74 | checked (34 + 40) | (74 n^2 + 140 n - 352) / 8 | (74 n^2 + 148 n - 886) / 8 | (74 n^2 - 268 n + 240) / 8 | (74 n^2 - 260 n + 114) / 8 | 394, 472, 688 |
| 73 | checked (33 + 40) | (73 n^2 + 146 n - 360) / 8 | (73 n^2 + 156 n - 901) / 8 | (73 n^2 - 262 n + 232) / 8 | (73 n^2 - 252 n + 99) / 8 | 393, 471, 685 |
| 72 | checked (33 + 39) | (72 n^2 + 152 n - 368) / 8 | (72 n^2 + 164 n - 916) / 8 | (72 n^2 - 256 n + 224) / 8 | (72 n^2 - 244 n + 84) / 8 | 392, 470, 682 |
| 71 | checked (33 + 38), dry run | (71 n^2 + 158 n - 376) / 8 | (71 n^2 + 172 n - 931) / 8 | (71 n^2 - 250 n + 216) / 8 | (71 n^2 - 236 n + 69) / 8 | 391, 469, 679 |
| 70 | checked (32 + 38), dry run | (70 n^2 + 164 n - 384) / 8 | (70 n^2 + 180 n - 946) / 8 | (70 n^2 - 244 n + 208) / 8 | (70 n^2 - 228 n + 54) / 8 | 390, 468, 676 |
| **69** | **checked (31 + 38)**, dry run; proof run on the 11-30 tables: UD 31 PASS 12-02, AX 38 running | (69 n^2 + 170 n - 392) / 8 | (69 n^2 + 188 n - 961) / 8 | (69 n^2 - 238 n + 200) / 8 | (69 n^2 - 220 n + 39) / 8 | 389, 467, 673 |

P = (1ud + 2ud) + (3ax + 4op): 35 + 45 plain = 80 (34 + 45 = 79 on the working tables); with boundary passes UD 34..31 and AX 42..38 (scoreboard.md), 31 + 38 = 69.
Whole cube: P (n-2)(n-4)/8 + (n-2)/2 (D + W) + 20 + 8 (even), P (n-3)(n-5)/8 + (n-3)/2 (D + M + W) + 20 + 8 (odd), W = 102 (relative 3-cycles + pair lines; + 8 once: parity 4 + the last orbit's 9-move steps 4; final 3x3x3 20);
centres only: drop W, the 4 and the 20.

## Published bounds for comparison (2026-11-06; ours with W 102, 12-03)

Our metric is the single-slice turn metric (SSTM: any one layer, quarter or half turn, counts 1). OBTM (outer block
turn metric) counts a turn of an outer block of k layers as 1, so k SSTM moves can be 1 OBTM move. An OBTM bound B for
the 5x5x5 (blocks of at most 2 layers) gives SSTM <= 2B.

| n | best published upper bound | in SSTM | ours, P 79 (certified) | ours, P 69 (GPU boundary pass) |
|---|---|---|---|---|
| 4 | 53 SSTM, 55 OBTM, 53 BTM (Shuang Chen, March 2015) [1][2] | 53 | 174 | 174 |
| 5 | 130 OBTM (xyzzy, Speedsolving forum, 2018-05-20; community computation, not independently checked) [3] | <= 260 (from 130 OBTM) | 213 | 213 |
| 6 | none found (lower bound 72 SSTM [4]) | - | 399 | 389 |
| 7 | none found (lower bound 95 SSTM [4]) | - | 477 | 467 |
| 8 | none found | - | 703 | 673 |
| 9 | none found | - | 820 | 790 |
| 10 | none found | - | 1086 | 1026 |
| N | Theta(N^2 / log N) (Demaine et al. 2011; constants not given) [5] | - | ~P N^2 / 8 | ~8.6 N^2 |

- For 4x4x4 the published reduction methods (phase searches over whole-cube subgroups) are far better than ours,
  which solves one orbit at a time; for 5x5x5 ours (213) is now below the 260 SSTM the 130 OBTM bound gives
  (xyzzy's SSTM length may be lower; not published). From 6x6x6 on, we found no published explicit upper bound in any
  metric, only lower bounds [4] and the asymptotic order [5].
- 4x4x4 history [2]: Norskog 79 slice turns (2006), 68 then 67 block turns (2007); Chen 57 OBTM (2013); Rokicki 57
  OBTM confirmed, 56 SSTM, 53 BTM (2015); Chen 55 OBTM, 53 SSTM (2015). A forum post claims 54 OBTM; not
  confirmed elsewhere.
- A 2026 social-media post (Math Cafe) quotes 92n^2 - 307n + 113 (odd n) and 92n^2 - 339n + 103 (even n) as upper
  bounds, without a source or proof; we could not trace it. Ours grows as about P n^2 / 8 (about 9.9 n^2 at P 79, 8.6 n^2 at 69).

- Centres only, explicit O(n^2): our nxnxn paper (~/arXiv_nxnxn_paper/main.tex, line ~935) bounds one centre orbit by
  12 three-cycles of 12 moves = 144, so all centres take at most 144 (n/2 - 1)^2 = 36 n^2 - 144 n + 144 moves.
  Our centres-only polynomial is (79 n^2 - 298 n + 280) / 8 at P 79 (about 8.6 n^2 at P 69),
  about 3.6 times smaller in the leading term. The paper's own asymptotic algorithms reach
  30.5 n^2 / lg n + o(n^2 / lg n) moves for the whole cube, which wins only for very large n.
- Reddit: r/Cubers, "I found a general formula for an upper bound of ..." (2018),
  https://old.reddit.com/r/Cubers/comments/8chfuu/ (found through a Hacker News comment; reddit blocks automated
  reading, so its formula and the 36 n^2 + O(n) comment are not checked here).
- Local archive: ~/old/drupal is a dump of the Domain of the Cube forum (159 nodes, to August 2013). It confirms the
  early 4x4x4 history: node 54 (Norskog, April 2006, 4x4x4 squares set), node 62 (Norskog, 79 STM, five stages),
  node 73 (Norskog, February 2007, 68 block turns), node 93 (Norskog, July/August 2007, 77 single-slice turns, then
  82 twist turns and 67 block turns). It has no bounds for 5x5x5 or larger. Node 30 (Jaap Scherphuis, 2005): the
  4x4x4 centres in at most 22 single-slice moves (two opposite colours onto any opposite pair in 9, then the
  other four in 13 with 63,063,000 positions; any final orientation). That is the same state space as our
  diagonal UD..LFRB stage (63,063,000) at 13 against our 18. Ours must keep every other centre orbit on every N
  and fix the frame; a 4x4x4-only solve has neither constraint.

References (fetched 2026-11-06; Speedsolving pages block automated reading, so [1][3][4] are as quoted by search
summaries and mirrors):
1. Speedsolving wiki, God's Algorithm, table of God's numbers: https://www.speedsolving.com/wiki/index.php?title=God%27s_Algorithm
2. W. Randelshofer, Virtual Cubes, Revenge Cube history of upper bounds, citing the Domain of the Cube forum
   (cubezzz.dyndns.org nodes 54, 73, 93, 525, 541): https://www.randelshofer.ch/rubik/virtual_cubes/revenge/instructions/4x_instructions_big.html
3. Speedsolving forum, "5x5x5 OBTM upper bound" (143 -> 141 -> 135 -> 134 -> 130 OBTM, 2017-2018): https://www.speedsolving.com/threads/5x5x5-obtm-upper-bound.61270/
4. Lower bounds: Speedsolving wiki [1]; T. Rokicki's counting lower bounds for NxNxN (2011, Domain of the Cube forum).
5. E. D. Demaine, M. L. Demaine, S. Eisenstat, A. Lubiw, A. Winslow, "Algorithms for Solving Rubik's Cubes", ESA 2011,
   arXiv:1106.5736: https://arxiv.org/abs/1106.5736
6. r/Cubers, "I found a general formula for an upper bound of ..." (2018), with a comment giving 36 n^2 + O(n):
   https://old.reddit.com/r/Cubers/comments/8chfuu/i_found_a_general_formula_for_an_upper_bound_of/
7. Our nxnxn paper (~/arXiv_nxnxn_paper): centres in 36 n^2 - 144 n + 144; whole cube 30.5 n^2 / lg n + o(n^2 / lg n).

## Stage by stage (what the polynomial adds up)

Solving order: every oblique pair, then the mids (odd n), then the diagonals, then corners (and midges on odd
n), then the wing orbits.  Each stage keeps what earlier stages solved (as methods.md states for each); edges
and corners may be scrambled until their own stages.  With k = (n-2)/2 (even) or (n-3)/2 (odd):

| component | how many | stages (worst line per stage) | per orbit | boundary merges | status |
|---|---|---|---|---|---|
| oblique chiral pair, P | k(k-1)/2 | 1ud 16 (both orbits' U pieces; other obliques keep U and D), 2ud 18 (D pieces), 3ax 23 (F/B vs L/R pieces onto their axis), 4op 22 (F vs B, L vs R) | **79** plain | 1ud + 2ud: 35 -> 31 (checked); 3ax + 4op: 45 -> 38 (checked) | 79 certified |
| mid (T-centre) orbit, M (odd n) | k | UD 18 (U and D pieces), LFRB 21 (the side ring) | **39** | none | certified |
| diagonal (X-centre) orbit, D | k | D 10, U 16 (D kept), LFRB 18 (U, D kept) | **44** | none | certified |
| corners (even n) | 1 | one stage, face turns only | **11** | none | exact (full BFS) |
| corners + midges (odd n) | 1 | one 3x3x3 solve (always a legal 3x3x3 position: earlier stages turn only faces and non-middle slices, apart from mid algorithms that restore the middle centre) | **20** | none | God's number |
| wing orbit, W | k | relative to the corner/edge frame: one parity fix for all orbits, then 3-cycles (pair lines when every one needs 9 moves); corners + edges last as one 3x3x3 (20) | **102** + 8 once | none | 12-03: certified lines (repo certificate/wing/relcycles.txt + relpairs.txt) + relneed step costs (<= 7 at need 10-12, <= 8 at need 9); earlier 104 + 8, 107 + 10, 113 + 4, 149 + 4 (pure 3-cycles), 162 (staged: 32 + 32 + 40 + 58) |

Even n: P k(k-1)/2 + (D + W) k + 20 + 8 with k = (n-2)/2, which is the polynomial above; odd n: P k(k-1)/2 +
(D + M + W) k + 20 + 8 with k = (n-3)/2 (W = 102; the + 8 is the wing parity fix 4 + the last wing orbit alone 4, the 20 the final 3x3x3).  Centres only: P k(k-1)/2 + D k (+ M k on odd n).

## Status (2026-11-24)

- **P <= 79 certified** (11-24, obl23pair-axis-2026-11-24: certcheck/axcheck and the independent udindcheck/axindcheck PASS on all four stages; small form 197 MB, expansion PASS; certruns/cert-2026-11-24): arena tail searches cleared every 1ud 17 (11-19, 1ud worst 16); 2ud 18s 287,575 -> 84,195, 3ax 23s 549 -> 484 (17-move tails > 2 h each: stuck).  certcheck/axcheck PASS on armory and on the laptop (copies in /var/tmp/orbitsolve/armory-2026-11-24); not yet a certificate.
- **P <= 69 checked** (dry run, 11-13 01:01): UD 31 + AX 38.  UD 31: gpuboundx covered all 7,958,829 1ud classes with a line over 13 in passes a (--stage-acts 4: 129,906 left), b (--stage-acts 5: 16,842), h (L4 + pools pair3/p8s10/p9/c12x/eg8, --prop 10: 3,796), i (L5 + pools: 2,820), j (+ --deep 2: 50), k (+ --slack 7 --deep 3: 0); gpubound --keep ud PASS: 220,726,760,863,456 colourings tried, 0 not solved; 63,649,344 1ud states with dA > 13, 0 without a block; CPU = GPU on 1,592 blocks (11.2 h, with --reorder: lines tried most-used first).  Evidence ~/orbitsolve-certsafe/obl23pair-P69-evidence-2026-11-13 (blocks 24.5 GB .zst, logs, scripts, sources).
- P <= 70 checked (dry run, 11-10 20:05): UD 32 (4,087,739 blocks, nearly all from stage moves only; gpubound PASS, 6.39e13 colourings, 0 not solved) + AX 38.  Evidence ~/orbitsolve-certsafe/obl23pair-P70-evidence-2026-11-10.
- P <= 71 checked (dry run): UD 33 + AX 38 (gpuaxbx covered all 7,263,089 classes in passes broad..f; gpuaxbcheck PASS 11-08 23:52: 147,437,136,202,996 positions tried, 0 not solved; 116,080,766 3ax states with d3 > 16, 0 without a block; CPU = GPU on 1,453 blocks; 10.6 h).  Same four stages as P 72.  Evidence ~/orbitsolve-certsafe/obl23pair-P71-evidence-2026-11-08 (logs, scripts, sources); the blocks (bnd/g38m.txt.zst, 7.9 GB) were deleted by a script glob bug and restored from an APFS snapshot, not yet copied into the evidence dir.
- P <= 72 checked (dry run): UD 33 (gpuboundx covered 981,333 classes; gpubound PASS, 5.24e12 colourings, 0 not solved) + AX 39 (gpuaxbx covered all 5,071,318 classes; gpuaxbcheck PASS, 4.17e13 positions, 0 not solved, 11-04 23:18).  All four stages = the obl23pair-axis-2026-11-04 certificate.  Evidence ~/orbitsolve-certsafe/obl23pair-P72-evidence-2026-11-05.  Boundary certificates at home (AX 39 blocks 10.3 GiB plain, UD 33 1.31 GiB).
- Tops of the certified stages: 1ud 740,855 at 16, 2ud 84,195 at 18, 3ax 484 at 23, 4op 14,535 at 22.  Later folds not yet in a certificate: arena fastsolve folds 2026-11-25 (1ud 677,867 at 16, 2ud 82,987 at 18, 3ax 484 at 23, 4op 14,535 at 22; see Working tables); earlier 1ud r1ud-si4, 2ud r2ud-si5 (217,884 at 18).
- Whole-cube solver from the certificates: certsolve (repo staged in ~/orbitsolve/repo; timing at the bottom of this file).
- **Table size for a solver:** about 28 MB (2.25M stored lines; the rest are one stage move from a shorter class).

## Current tables (classes by length; P <= 79 plain, certified)

P = 1ud + 2ud + 3ax + 4op, each stage from the previous one's goal, classes up to the stage symmetries.  The certificate
obl23pair-axis-2026-11-24 = arena folds 1ud f105, 2ud f111, 3ax f15, 4op f8 (previous: obl23pair-axis-2026-11-04, P 80).

| length | 1ud | 2ud | 3ax | 4op |
|---|---|---|---|---|
| 0 | 1 | 1 | 1 | 1 |
| 3 | 12 |  |  |  |
| 4 | 32 |  | 4 | 4 |
| 5 | 256 | 16 | 22 | 6 |
| 6 | 1,231 | 44 | 58 | 8 |
| 7 | 5,619 | 212 | 101 | 37 |
| 8 | 23,338 | 326 | 506 | 125 |
| 9 | 99,131 | 1,280 | 2,022 | 268 |
| 10 | 382,173 | 11,168 | 8,088 | 636 |
| 11 | 1,100,792 | 22,916 | 24,726 | 1,611 |
| 12 | 1,836,796 | 48,784 | 77,071 | 4,469 |
| 13 | 2,800,100 | 140,649 | 225,254 | 12,143 |
| 14 | 4,089,294 | 276,668 | 444,068 | 30,653 |
| 15 | 3,040,221 | 476,862 | 829,221 | 54,620 |
| 16 | 740,855 | 888,874 | 1,492,065 | 86,327 |
| 17 |  | 984,940 | 2,191,791 | 165,467 |
| 18 |  | 84,195 | 2,363,659 | 305,609 |
| 19 |  |  | 1,633,820 | 406,381 |
| 20 |  |  | 828,640 | 311,944 |
| 21 |  |  | 208,921 | 113,543 |
| 22 |  |  | 35,762 | 14,535 |
| 23 |  |  | 484 |  |
| **classes** | **14,119,851** | **2,936,935** | **10,366,284** | **1,508,387** |
| **longest** | **16** | **18** | **23** | **22** |

## Working tables (2026-11-25 14:49; arena fastsolve tail folds, not yet in a certificate)

Arena fastsolve (300/700/1400 GB tables) shortens the tails of the longest lines; each fold merges them (vline-checked),
propagates with certextend and checks (certcheck --keep ud / axcheck PASS).  Cells show certified -> now where they
differ.  Plain sum **79** (certified 79).  Stages: armory /var/tmp/orbitsolve/fsfold/1ud-f110, 2ud-f113, 3ax-f15, 4op-f8.

| length | 1ud (f110) | 2ud (f113) | 3ax (f15) | 4op (f8) |
|---|---|---|---|---|
| 0 | 1 | 1 | 1 | 1 |
| 3 | 12 |  |  |  |
| 4 | 32 |  | 4 | 4 |
| 5 | 256 | 16 | 22 | 6 |
| 6 | 1,231 | 44 | 58 | 8 |
| 7 | 5,619 | 212 | 101 | 37 |
| 8 | 23,338 | 326 | 506 | 125 |
| 9 | 99,131 | 1,280 | 2,022 | 268 |
| 10 | 382,173 | 11,168 | 8,088 | 636 |
| 11 | 1,100,792 | 22,916 | 24,726 | 1,611 |
| 12 | 1,836,796 -> **1,836,878** | 48,784 | 77,071 | 4,469 |
| 13 | 2,800,100 -> **2,802,520** | 140,649 | 225,254 | 12,143 |
| 14 | 4,089,294 -> **4,120,622** | 276,668 -> **276,675** | 444,068 | 30,653 |
| 15 | 3,040,221 -> **3,069,379** | 476,862 -> **477,044** | 829,221 | 54,620 |
| 16 | 740,855 -> **677,867** | 888,874 -> **890,327** | 1,492,065 | 86,327 |
| 17 |  | 984,940 -> **984,506** | 2,191,791 | 165,467 |
| 18 |  | 84,195 -> **82,987** | 2,363,659 | 305,609 |
| 19 |  |  | 1,633,820 | 406,381 |
| 20 |  |  | 828,640 | 311,944 |
| 21 |  |  | 208,921 | 113,543 |
| 22 |  |  | 35,762 | 14,535 |
| 23 |  |  | 484 |  |
| **classes** | **14,119,851** | **2,936,935** | **10,366,284** | **1,508,387** |
| **longest** | **16** | **18** | **23** | **22** |

## Certificates

Each directory holds MANIFEST and stages/ (plus boundaries/ where approved); checkers in methods.md.

| result | where |
|---|---|
| **P 79** (1ud 16 + 2ud 18 + 3ax 23 + 4op 22; arena folds) | ~/orbitsolve-certsafe/obl23pair-axis-2026-11-24 and -small (all checks PASS, independent ones too; logs and SHA256SUMS in certruns/cert-2026-11-24) |
| P 80, all four stages lowered 2026-11-04 (tops: 1ud 5,294 at 17, 2ud 287,575 at 18, 3ax 549 at 23, 4op 14,965 at 22) | ~/orbitsolve-certsafe/obl23pair-axis-2026-11-04 (certcheck --keep ud and axcheck PASS; independent .tws checks udindcheck.py / axindcheck.py PASS on all four stages; read-only; checks and SHA256SUMS in certruns/cert-2026-11-04) |
| **P 80** (1ud 17 + 2ud 18 + 3ax 23 + 4op 22) | ~/orbitsolve-certsafe/obl23pair-axis-P80-2026-11-01 |
| **P 69 evidence** (UD 31 blocks, search/merge/check logs, scripts, sources; AX 38 as P 71) | ~/orbitsolve-certsafe/obl23pair-P69-evidence-2026-11-13 |
| P 70 evidence (UD 32 blocks, logs, scripts, sources) | ~/orbitsolve-certsafe/obl23pair-P70-evidence-2026-11-10 |
| P 71 evidence (AX 38 search and check logs, scripts, sources; blocks to be added) | ~/orbitsolve-certsafe/obl23pair-P71-evidence-2026-11-08 |
| P 72 evidence (UD 33 + AX 39 blocks, check logs) | ~/orbitsolve-certsafe/obl23pair-P72-evidence-2026-11-05 |
| P 73 evidence (UD 33 + AX 40) | ~/orbitsolve-certsafe/obl23pair-P73-evidence-2026-11-04 |
| P 77 evidence (42 boundary blocks, check log) | ~/orbitsolve-certsafe/obl23pair-axis-P77-evidence-2026-11-02 |
| UD 34 evidence (1ud/2ud boundary blocks, boundcheck PASS) | ~/orbitsolve-certsafe/obl23pair-UD34-evidence-2026-11-04 |
| 3ax/4op working certificate | ~/orbitsolve-certsafe/obl23pair-axis-2026-10-29 (3ax c45, 4op c32) |
| P 80 with the rings (superseded) | ~/orbitsolve-certsafe/obl23pair-relaxed-P80-2026-10-27 |
| D 44, M 39, W 102 + 8 (107 method + relneed step costs; relneed logs /var/tmp/orbitsolve/relneed) / 104 + 8 / 107 + 10 / 113 + 4 / 149 + 4 (pure 3-cycles) / 162 (staged) | cert/diag/centres-first, cert/mid/centres-first; repo certificate/wing/relpairs.txt + relcycles.txt, cycles.txt (= cert/wing3/cycles.txt); cert/wing/centres-kept |

## Open

- Arena fastsolve campaign (2026-11-11..): 1ud at 16 since 11-19; 2ud lists paused; whole arena on 3ax 17-move tails (s17a, 0/417 after 4 h): user to choose the next step; refold every ~2 h (journal.md).  Certificate for 79 when the user asks.
- At home: arena-plan.md (deep in-memory tables on arena, 1.5 TB; move sets and campaign order).
- AX 38 (P 71): copy the restored blocks into the evidence dir.
- 1ud: resume the -si run (full lines from chunk caaagh, tails2 15s) and fold; 2ud: running.  Neither the r1ud-si3 stage nor 2ud-t is in a certificate yet.
- Write ax-m3 / 4op-m1 into the certificate and axcheck; axbcheck 41 (and 40) at home; boundary certificates at home.
- Later: UD 33 (needs fewer 2ud 18s; GPU boundary, TODO.md L); a dense coset solver for 3ax+4op (idea, user's call; journal.md).
- twsearch: the table-load fix is upstream (c73aa20); shared-memory options on branch shm-tables (CI green, no PR yet); still to upstream: the -si bug, --prefixslack, the full-disk write guard (twsearch.md).

## Solver timing (certsolve, 2026-11-07)

100x100x100, seed 100: 1,176 oblique pairs; laptop (M3 Max), single-threaded search, load 2–3.6 from the GPU agent, so cycles and instructions (proc_pid_rusage) count more than wall time. One cube and a heavy-tailed distribution, so the means are rough. Bounds below the certified ones are empirical: the solver searched until each pair fitted, it is not a proof.

Fixed costs: oblique tables 1.6–1.9 s; boundary actions 19.4 s (222 G instr, 71 G cycles, single-threaded, only with --bound); other tables 0.6 s.

Plain (table lines only, P 80, no search): phase 1 16 ms, phase 2 12 ms (0.014 / 0.011 ms, ~0.05 M cycles per pair); whole solve 1.98 s.

**1ud + 2ud budget** (3ax + 4op at 45, never searched):

| UD | pairs searched | per searched pair | cycles mean / max | phase |
|---|---|---|---|---|
| 34 | 0 | – | – | 0.04 s |
| 33 | 12 | 2.81 s | 10.2 G / 15.9 G | 33.8 s |
| 32 | 57 | 2.21 s | 8.1 G / 13.2 G | 126 s |
| 31 | 206 | 2.04 s | 7.4 G / 14.3 G | 420 s |
| 30 | – | – | – | over 30 min (stopped) |

**3ax + 4op budget** (1ud + 2ud at 35, never searched):

| AX | pairs searched | per searched pair | cycles median / mean / max | phase |
|---|---|---|---|---|
| 44, 43 | 0 | – | – | 0.01 s |
| 42 | 1 | 353 ms | 0.82 G | 0.38 s |
| 41 | 6 | 181 ms | – / 0.51 / 0.80 G | 1.1 s |
| 40 | 26 | 145 ms | – / 0.47 / 0.81 G | 3.8 s |
| 39 | 69 | 134 ms | – / 0.45 / 1.02 G | 9.3 s |
| 38 | 158 | 107 ms | – / 0.36 / 0.95 G | 16.9 s |
| 37 | 323 | 96 ms | – / 0.33 / 0.96 G | 31.0 s |
| 36 | 506 | 87 ms | – / 0.30 / 0.99 G | 44.0 s |
| 35 | 691 | 2.94 s | 0.25 / 10.5 / 3,602 G | 2,032 s |
| 34 | – | – | – | over 90 min (stopped) |

At AX 35 all pairs fitted (worst 69, mean 62.06), but one pair took about 1,000 s, half the phase; the other 690 had median 0.25 G cycles (~70 ms), 99% 0.70 G. Down to 36 one action plus a table line nearly always suffices; at 35 more pairs need the second (deep) action, and the tail grows sharply. Every finished run: 0 over a bound.

N=20 (180 pairs) with the budgets below the proved P 72: P 69 as 32+37, 33+36 and 31+38, and P 67 as 31+36 (82 s), all fitted; P 65 (30+35) stopped after 9 min.

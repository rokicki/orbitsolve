# Diagonal, mid and wing orbits: certified bounds, how they work, the data and the solver

For an agent on another project that wants to solve (or bound) the diagonal, mid and wing orbits of an
n x n x n cube.  Everything here is in the public repository **https://github.com/rokicki/obliques**
(local clone: `~/orbitsolve/repo`).  Paths below are relative to that repository unless absolute.
Wings (2026-11-28): the default is now **3-cycles relative to the frame** (W = 113, `certificate/wing/relcycles.txt`;
with the pair lines of `relpairs.txt` W = **107** per orbit + 10 once, see below),
which changes the solve order: the corners (and edges) are solved last, as one 3x3x3.  This is committed in the
local clone `~/orbitsolve/repo`, pushed to GitHub 11-28 (with interleaving, relcores.txt, --wingsetup).

## Results

Metric: single-slice turn metric (SSTM): a quarter or half turn of any one layer counts 1.

| orbit | bound per orbit | stages (worst of each) | certificate data |
|---|---|---|---|
| diagonal (X-centres), every n | **D = 44** | D 10, U 16, side ring 18 | `certificate/diagonal/` (72 KB) |
| mid (T-centres), odd n | **M = 39** | U and D 18, side ring 21 | `certificate/mid/` (244 KB) |
| wing orbit, relative to the frame (keeps all centres; corners, midges and other wings move only as outer turns move them) | **W = 107, plus 10 once per cube** | one shared parity fix (4 + 5 per odd orbit) + relative 3-cycles of at most 9 moves; when every unsolved orbit needs a 9-move 3-cycle, a pair line (<= 17) lowers two orbits at once | `certificate/wing/relcycles.txt` (73 KB) + `relpairs.txt` (34 KB) |
| then corners and edges (midges on odd n, the paired wings on even n) | **20** | one 3x3x3 solve, God's number | none needed |
| wing orbit, pure 3-cycles (keeps corners, midges, other wings in place; `--purewings`) | W = 149, plus 4 once | parity fix + at most 12 three-cycles of at most 12 moves | `certificate/wing/cycles.txt` (101 KB) |
| wing orbit, staged (oldest, `--stagedwings`) | W = 162 | 4 wings 32, 4 wings 32, 5 wings 40, last 11 wings 58 | `certificate/wing/actions.txt` (144 KB) |
| corners (even n) / corners + midges (odd n), with `--purewings` or `--stagedwings` | 11 / 20 | full BFS of the corner group / God's number | none needed |

All are certified: the checkers in `tools/` verify every line, coverage of every stage position,
and the side effects on every cube size and orbit depth (see Checking).  Each certificate is written once
on a reference cube and works for **every orbit of that kind on every n**, by renaming one slice depth.

## The model

- **Orbits.**  A centre orbit is a set of 24 pieces named by its offset from a face corner.  For depth d
  (counting layers from the outside, d >= 2): the diagonal orbit at depth d is the X-centres turned by
  slice d (d = 2..floor(n/2)); on odd n the mid orbit at depth d is the T-centres between slice d and the
  middle layer (d = 2..(n-1)/2); the wing orbit at depth d is the 24 edge pieces turned by slice d
  (d = 2..n/2).
- **Colours.**  Centre pieces of one colour are interchangeable: a centre stage only has to bring each
  colour's four pieces onto their face.  Wings are 24 distinct pieces.  On odd n a scramble may turn the face
  centres; colours are then named by the face their centre is on.
- **Order** (the whole-cube solve in `solver/certsolve`): oblique pairs, then each mid orbit (odd n),
  then each diagonal orbit, then each wing orbit (relative to the frame), then corners and edges as one 3x3x3
  (with `--purewings`/`--stagedwings`: corners and midges before the wings).  Each stage keeps everything
  solved before it.  Two order facts matter:
  - mid lines keep every other centre **except the diagonals** (they may change diagonal colours), so
    mids go before diagonals;
  - diagonal lines keep every other centre facelet (other diagonals, obliques, mids, face centres);
  - wing algorithms keep every centre colour-solved and leave corners, midges and the other wing orbits
    in place; edges and corners may move during the centre stages.
- **Stages.**  A stage `<solved>..<target>` keeps the `<solved>` groups home and solves `<target>`
  (a group = the four pieces of one face colour, named by face letter U L F R B D; `none` = nothing):
  - diagonal: `none..D` (10,626 positions, worst 10), `D..U` (4,845, worst 16), `UD..LFRB` (63,063,000, worst 18): 10 + 16 + 18 = 44;
  - mid: `none..UD` (51,482,970, worst 18), `UD..LFRB` (63,063,000, worst 21): 18 + 21 = 39;
  - wing, staged (wings named `a` + k in `solver/certcube.h`'s `wingFacelets` order, 6x6x6, depth 2):
    `none..abcd` (255,024, 32), `abcd..efgh` (116,280, 32), `abcdefgh..ijklm` (524,160, 40),
    `abcdefghijklm..nopqrstuvwx` (39,916,800, 58): 32 + 32 + 40 + 58 = 162.

## Wings by 3-cycles relative to the frame (W = 113 + 4 once, then 20)

The **frame** is the corners, the midges and the other wing orbits: only outer turns move them, so they always
form a legal 3x3x3 position (on even n the frame's edges are virtual).  Outer turns never move a centre off its
face.  So a wing orbit only has to be solved **relative to the frame**, and one 3x3x3 solve at the very end
(at most 20 face turns) puts the frame home and every wing orbit with it.

- **Relative effect.**  For a line with wing permutation W (on the 6x6x6 reference at depth 2) and outer-turn
  permutation G (the same line with its slice turns deleted), the relative effect is R = G^-1 W.
  - Trailing outer turns don't change R, so a commutator `A B A' B'` with B outer can drop B'.
  - Leading outer turns h conjugate R (R(hM) = h^-1 R h), so they act as one-sided setups with no undo.
  - Example: `2U' R U R' 2U` is a relative 3-cycle in 5 moves; pure 3-cycles need at least 8.

The method:

1. **Parity fix, once for the whole cube.**  Let X be the wing depths whose orbit is an odd permutation
   (relative to the frame; the same parity as the actual one).  If X is not empty, play
   `S D2 S D2 S D2 S D2 S`, where S = a clockwise quarter turn `dF` of the slice at depth d for every d in X.
   That is 4 + 5|X| moves.  It keeps every centre colour-solved, everything else in place, and makes every
   orbit in X even.
2. **Each orbit.**  An even relative permutation p needs need(p) = (24 - #odd-length cycles of p)/2 <= 12
   three-cycles.  Some 3-cycle always lowers need by exactly one.  At a drifted frame F a line acts as
   F^-1 R F, again a 3-cycle, so all 4,048 stay available.  The line for a 3-cycle comes from `relcycles.txt`
   (depth 2 -> d).  certsolve interleaves the orbits (they share the frame): each step plays, over every
   unsolved orbit, the line with the fewest moves per unit of need removed, from the 3-cycles and the
   multi-cycle lines of `relcores.txt` (1,061 symmetry classes; expand under the 48 symmetries and inversion).
   Each step costs at most 9 per unit of its own orbit's need, so the bound holds.  (`--wingorder seq`: one
   orbit at a time, beam over 3-cycles only.)
3. **Corners and edges last.**  One two-phase 3x3x3 solve, at most 20.  On odd n the edges are the midges.  On
   even n the solver starts a virtual frame with edges whose permutation parity matches the corners', tracks
   it through every outer turn, and solves corners + those edges; the paired wings come home with them.
4. **Bound.**  Per orbit 5 + 12 x 9 = 113, plus 4 once, plus 20 once (on even n this replaces the 11 of
   a corners-only solve).
5. **Pairs: 107.**  `relpairs.txt` has 768 lines (one per class under the 48 symmetries; expand them): 6x6x6
   sequences with depth 2 = one orbit and depth 3 = another (map to any two distinct orbit depths).  For every
   ordered pair of relative 3-cycles whose relcycles.txt line has 9 moves (192 x 192), some image does both in
   at most 17.  Index each image by (R of the depth-2 orbit with depth-3 turns deleted, R of the depth-3 orbit
   with depth-2 turns deleted and 3 read as 2).  Step rule: play a line costing at most 8.5 per unit of need
   (any 3-cycle of at most 8 moves) when one exists; otherwise every unsolved orbit needs a 9-move 3-cycle, and
   with two or more unsolved play a pair line for two of them; only a last orbit alone takes 9-move steps.
   Bound: 5 + 12 x 8.5 = **107** per orbit, plus 4 + 6 once, plus 20.  `bin/wingpaircheck
   certificate/wing/relcycles.txt certificate/wing/relpairs.txt` checks it.

`relcycles.txt`: 4,048 lines, one per relative 3-cycle, lengths 5:864 6:2480 7:248 8:264 9:192.  To use it,
compute each line's R on the 6x6x6 reference and index the lines by it.  Typical cost: about 46 moves per orbit
at n = 20 (interleaved, with relcores.txt), 57 one orbit at a time, against about 90 for pure 3-cycles
(`cycles.txt`, W 149) and about 120 staged (W 162).  `bin/wing3check certificate/wing/relcores.txt --cores`
checks the multi-cycle lines' side effects.
The final 3x3x3 then averages about 20 (two-phase stops at the first solution of at most 20).

Pure 3-cycles (`--purewings`) keep corners and midges in place: the same method with `cycles.txt` (4,048 lines,
longest 12; the cheapest per 3-cycle among `actions.txt` and twsearch-optimal 3-cycles; `actions.txt` alone has
some at 13), corners solved before the wings.

## Notation and depth substitution

Plain text, one solving sequence per line, standard notation: `R`, `R'`, `R2` outer face; `2R'` = second
layer from R, counter-clockwise.  Files list only sequences, never positions: a line's position is the
one its sequence solves (the sequence inverted, applied to the solved stage).  `wNN.txt` holds the lines
whose position has NN target pieces off home.

- **Diagonal**, reference 6x6x6: moves of depth 1 and 2.  For the orbit at depth d, play every depth-2
  move at depth d.
- **Mid**, reference 7x7x7: depths 1, 2 and 3; depth 2 -> d, depth 3 -> the middle layer ((n+1)/2).
- **Wing**, reference 6x6x6: depths 1 and 2; depth 2 -> d.

Examples: diagonal `F' 2F2 2D 2F2 B' 2R2 ...`; mid `3L 3U' 2B' 3U 2B 3L'`.

## The concise form and how the full tables are rebuilt

The full certificates (a line for every symmetry class) are big (diagonal 187 MB, mid 353 MB, wing 4.6 GB;
local only: `~/orbitsolve/cert/diag/centres-first`, `cert/mid/centres-first`, `cert/wing/centres-kept`).
What is distributed is a **concise form** that rebuilds them:

- **Diagonal and mid** (`certificate/{diagonal,mid}/stages/STAGE/wNN.txt`, a subset of the full lines;
  diagonal keeps 633 lines in all, mid 3,926).  The actions of a stage are its 18 face turns plus every
  kept line of at most 6 moves, under the 48 cube symmetries and inversion, each costing its move count,
  restricted to those that keep the stage's placed colours home.  A Dijkstra search over the stage
  positions, from the goal and from each kept line's position and its stage-symmetric images (at that
  line's length), reaches every position within the stage worst.  A position's solving sequence = the
  actions along its path, then the kept line it reaches.  States are ranked densely: per target group in
  order, the colex rank of its 4 positions among the free positions.
  Code: `solver/certrest.h`, `struct ColStage` (`build()` near line 223, line lookup near 313, 429).
  Made by `tools/colconcise.cpp`.
- **Wing, staged** (`certificate/wing/actions.txt`; the 3-cycle method needs no rebuild): 5,332 wing algorithms, one per distinct permutation of the 24
  wings (the cheapest), each keeping every centre colour-solved and corners, midges and other wing orbits
  in place.  A stage uses the algorithms that keep its placed wings home; a Dijkstra search from the goal
  over the stage positions (each algorithm costing its move count) reaches every position within the
  worst.  A position's sequence = the algorithms along its path, concatenated.
  Code: `solver/certrest.h`, `struct WingStage` (`build()` near line 519).

Each `MANIFEST` states the stages, sizes, worsts and this rule.

## The solver

`solver/certsolve.cpp` (with `solver/certrest.h`, `certcube.h`, `certcache.h`; cube model = brobdicube's
xcube in `solver/brob`; independent sticker simulator `solver/sim`).  It solves a whole n x n x n cube
(n >= 6) from the certificates alone and checks every stage against its bound.

```
cd repo && make                              # bin/certsolve and the CPU tools (C++20)
bin/certsolve 10 -M 5 --seed 1               # five random 10x10x10 positions
bin/certsolve 9 -R -o -d --verify            # scramble, write the solution (one line per orbit/stage set,
                                             #   -d labels stage lengths), replay on the sticker simulator
bin/certsolve 12 -i -o < scramble.txt        # scramble from stdin (-f: Kociemba facelet string)
bin/certsolve                                # no arguments: every option
```

- **Wings** by default: parity fix + relative 3-cycles from `certificate/wing/relcycles.txt`, then the final 3x3x3.
  - `--wingbeam B` sets the beam width (default 8, about 0.1 s per 20x20x20 cube; 1 = greedy).
  - `--purewings`: pure 3-cycles of `cycles.txt` (W 149); `--stagedwings`: the staged tables (W 162, 33 s more to build).
  - The parity fix and the final corners/edges solve appear as their own lines in `-o` output.
  - Whole cubes on n = 6 to 13, 16, 17, 20 and 21 replay SOLVED on the sticker simulator.
- First run rebuilds the tables (all of them, including the oblique ones, but not the staged wing tables): about 10 minutes on a 16-core
  M3 Max, plus about 18 minutes for the mid tables the first time an odd n is solved, about 5 GB of memory.
  Cached in `~/.cache/certsolve` (`--cache DIR`, `--nopersist`; about 2 GB); later runs start in seconds.
- To reuse only the diagonal/mid/wing parts in another program, `ColStage` and `WingStage` in
  `certrest.h` are the pieces to lift: build from the certificate directory, then ask for the line of a
  colouring (centres) or wing permutation, then substitute the depth as above.  The mapping from
  certificate positions to an actual cube's slots is the equivariant map in `certrest.h` (near line 581).

## Checking

```
bin/diagcheck certificate/diagonal/stages/UD..LFRB --nocover   # side effects on every n 4..12, every depth
bin/midcheck  certificate/mid/stages/UD..LFRB --nocover        # every odd n 5..MAXN, every depth
bin/wingcheck certificate/wing/...                             # see its header for the stage layout
```

```
bin/wing3check certificate/wing/relcycles.txt --relative   # the default (relative) method, 1 s
bin/wing3check certificate/wing/cycles.txt                 # pure 3-cycles
```

`wing3check` (`tools/wing3check.cpp`, built by `make`) checks four things:
1. Every line is legal and a 3-cycle, and has no side effects on N 4..maxn at every depth.  With `--relative`
   the 3-cycle is the relative effect R, and "no side effects" means centres keep their colour and every
   corner, midge and other-orbit facelet ends where the line's outer turns alone take it.
2. All 4,048 three-cycles are present, and the longest line.
3. For all 793 cycle types of an even permutation of 24, some 3-cycle lowers need by one, and need is
   at most 12.  The 3-cycles are closed under conjugation and need depends only on cycle type, so one
   permutation per type suffices.
4. The parity fix, on every N 4..maxpar and every non-empty set of odd orbits: centres keep their colour,
   corners, midges and the other orbits stay, and the chosen orbits become odd.

It passes with maxn 12 and 16 and maxpar 20 (1,515 parity cases), and rejects planted faults: a missing
3-cycle, a centre-breaking 3-cycle, a non-3-cycle line, and a wrong parity sequence.

Each checker uses only `certcube.h` (nothing from the solver).  It checks legal moves, the stated count of
misplaced pieces, one line per symmetry class, coverage of every stage position (needs the full forms,
which are not in the repository and are local only: `~/orbitsolve/cert/.../centres-first`, `centres-kept`;
the concise rule above rebuilds every position within the stated worst), and side effects: for every n up to `--maxn` (defaults: diagcheck 12, midcheck 11, wingcheck 10) and every orbit depth, the
depth-d orbit moves exactly as on the reference cube and every other centre facelet (and, for wings,
corner, midge and other-wing facelet) stays put.  A line uses only outer turns and one slice depth (plus
the middle layer for mids), so its effect on other orbits does not depend on n; the n <= 12 check covers
all n in practice (an argument, not a machine check beyond 12).

## Oblique pairs (download from the repository)

The oblique centres (chiral pairs (p, q) / (q, p), x != y) are most of the cube for large n: there are
k(k-1)/2 pairs, and they give the n^2 term.  Four stages per pair (1ud, 2ud, 3ax, 4op), written once for
the pair (2,3)/(3,2) of a 6x6x6 and valid for every pair (layers 2, 3 -> p+1, q+1).

- **P = 79 per pair certified** (16 + 18 + 23 + 22, 2026-11-24).  The repository still holds the earlier
  P = 80 certificate (`certificate/oblique/`, small form, 206 MB); `certsolve` uses it.
- Boundary passes (bounding two consecutive stages together) gave **P <= 69** as a dry run.  A solver
  that *guarantees* that needs either the boundary blocks (~32 GB, deleted) or a solver search proven to
  contain the finder's, rerun on one fixed set of tables: not done yet.  P 72 is likely reachable with
  existing data (`certsolve --bound` on the 11-04 certificate) but not yet confirmed.
- The oblique data is too big to send directly, but it is public: clone https://github.com/rokicki/obliques
  and use `certificate/oblique/` (P = 80 small form, 206 MB plain text, about 60 MB as a git download).
  `bin/certsolve` reads it by default and rebuilds the four stage tables in about 1.5 minutes (then cached).
  The P = 79 certificate is not in the repository yet; it will replace the P = 80 one after the boundary
  passes are redone on it.  Background: `~/orbitsolve/upperbound5.md` (results), `methods.md` (how it works).

## Whole-cube bound

With k = (n-2)/2 (even n) or (n-3)/2 (odd n): even n: P k(k-1)/2 + (D + W) k + 20 + 10; odd n:
P k(k-1)/2 + (D + M + W) k + 20 + 10, with D = 44, M = 39, W = 107 (the 10 is the wing parity fix 4 plus 6 for a
last wing orbit alone, the 20 the final 3x3x3).  Pure 3-cycles: W = 149 and 11 instead of 20 on even n; staged: W = 162, no + 4.  Centres only: drop W,
the 4 and the 20.  P = 80: even n 10 n^2 + 15.5 n - 41, odd n 10 n^2 + 15 n - 105 (n = 5: 220, 6: 412, 7: 490).

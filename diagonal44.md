# Diagonal, mid and wing orbits: certified bounds, how they work, the data and the solver

For an agent on another project that wants to solve (or bound) the diagonal, mid and wing orbits of an
n x n x n cube.  Everything here is in the public repository **https://github.com/rokicki/obliques**
(local clone: `~/orbitsolve/repo`).  Paths below are relative to that repository unless absolute.
The 3-cycle wing method (2026-11-28: `certificate/wing/cycles.txt`, `tools/wing3check.cpp`, certsolve's new
default) is in the local clone; until it is pushed, use `~/orbitsolve/repo` for it.

## Results

Metric: single-slice turn metric (SSTM): a quarter or half turn of any one layer counts 1.

| orbit | bound per orbit | stages (worst of each) | certificate data |
|---|---|---|---|
| diagonal (X-centres), every n | **D = 44** | D 10, U 16, side ring 18 | `certificate/diagonal/` (72 KB) |
| mid (T-centres), odd n | **M = 39** | U and D 18, side ring 21 | `certificate/mid/` (244 KB) |
| wing orbit, keeping all centres, corners, midges and other wings | **W = 149, plus 4 once per cube** (3-cycle method) | one shared parity fix (4 + 5 per odd orbit) + at most 12 three-cycles of at most 12 moves | `certificate/wing/cycles.txt` (101 KB) |
| wing orbit, staged (older method, `certsolve --stagedwings`) | W = 162 | 4 wings 32, 4 wings 32, 5 wings 40, last 11 wings 58 | `certificate/wing/` (144 KB) |
| corners (even n) / corners + midges (odd n) | 11 / 20 | full BFS of the corner group / God's number | none needed |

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
  then each diagonal orbit, then corners (and midges), then each wing orbit.  Each stage keeps everything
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

## Wings by 3-cycles (W = 149 + 4 once)

Better, both in the worst case and on average (about 90 moves per orbit with the default beam, against about 120 staged), and
the data is a list of 4,048 lines with no table to rebuild.

1. **Parity fix, once for the whole cube.**  Let X be the wing depths whose orbit is an odd permutation
   of its 24 wings.  If X is not empty, play `S D2 S D2 S D2 S D2 S`, where S = a clockwise quarter turn
   `dF` of the slice at depth d for every d in X (these turns commute).  That is 4 + 5|X| moves.  It keeps
   every centre colour-solved, corners and midges in place, and the orbits outside X in place.  Each orbit
   in X becomes even, because each S is one 4-cycle of that orbit, played 5 times, and D2 is even.
2. **Each orbit separately.**  The orbit is now an even permutation p of 24 wings.  It needs
   need(p) = (24 - number of odd-length cycles of p) / 2 three-cycles, which is at most 12.  Some 3-cycle
   always lowers need by exactly one, so apply such 3-cycles until the orbit is solved:
   - greedy: the cheapest 3-cycle that lowers need, each step;
   - or a small beam search over sequences (certsolve's default, width 8): 90.6 greedy, 89.6 beam 8, 88.5 beam 64
     moves per orbit at n = 20.

   The line for a 3-cycle comes from `cycles.txt` (depth 2 -> d).
3. **Bound.**  12 lines of at most 12 moves, plus at most 5 parity moves, per orbit, plus 4 once:
   **149 per orbit + 4**.

`cycles.txt` holds one solving sequence per 3-cycle (lengths 8:2400 9:912 10:640 11:48 12:48).  To use it,
compute each line's wing permutation on the 6x6x6 reference at depth 2 and index the lines by it.  The
lines are the cheapest per 3-cycle among `actions.txt` and twsearch-optimal 3-cycles (under symmetry and
inversion).  `actions.txt` alone gives every 3-cycle but needs 13 moves for some, so it cannot replace
this file.  It is in the repository as `certificate/wing/cycles.txt` (stated in `certificate/wing/MANIFEST`).
This is `certsolve`'s default wing method.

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

- **Wings** by default use the parity fix + 3-cycles from `certificate/wing/cycles.txt`.
  - `--wingbeam B` sets the beam width (default 8, about 0.1 s per 20x20x20 cube; 1 = greedy).
  - `--stagedwings` selects the older staged tables (W 162, 33 s more to build).
  - The parity fix appears as its own line in `-o` output.
  - Whole cubes on n = 6 to 12, 15, 16 and 20 replay SOLVED on the sticker simulator.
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
bin/wing3check certificate/wing/cycles.txt --maxn 12 --maxpar 20   # the 3-cycle method, 0.5 s
```

`wing3check` (`tools/wing3check.cpp`, built by `make`) checks four things:
1. Every line is legal and a 3-cycle, and has no side effects on N 4..maxn at every depth.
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

With k = (n-2)/2 (even n) or (n-3)/2 (odd n): even n: P k(k-1)/2 + (D + W) k + 11; odd n:
P k(k-1)/2 + (D + M + W) k + 20, with D = 44, M = 39, W = 149, plus 4 once for the wing parity fix
(W = 162 and no + 4 with the staged wings).  Centres only: drop W, the 4 and the corner term.

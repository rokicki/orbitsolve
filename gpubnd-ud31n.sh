#!/bin/bash
# gpubnd-ud31n.sh (2026-11-30): UD 31 boundary run for the P 69 proof on the tables certsolve plays: the expansion
#   (repo certsolve --expand) of the small form of obl23pair-axis-2026-11-30 (P 79: 1ud f110, 2ud f113).
#   Same recipe as uduse2.sh (the 11-12 UD 31 run): passes a --stage-acts 4, b --stage-acts 5, h L4 + pools --prop 10,
#   i L5 + pools, j h + --deep 2 --deepprop 6, k h + --slack 7 --deep 3 --deepprop 8, each on the previous pass's left
#   classes; merge (mergeN.py); gpubound.zst --keep ud --reorder 6 --reorder-iters 3 --k1 8 (as u31chk2.sh).
#   Waits for certruns/cert-2026-11-30/build.sh to finish with the expansion checked.  Same binaries as 11-12
#   (devtools/gpu/gpuboundx.p2, gpubound.zst).  Outputs /var/tmp/orbitsolve/ud31n; notes to journal.md + scoreboard.md.
#   gpubnd-ud31n.sh FROM: start at pass FROM (earlier passes' .txt.zst / .left kept).
X=31; P=n31; FROM=${1:-a}
G=/var/tmp/orbitsolve/ud31n; Z=/var/tmp/orbitsolve/cert1130/exp/stages; T=~/orbitsolve/devtools/gpu; TH=12
B=~/orbitsolve/certruns/cert-2026-11-30/build.log
J=~/orbitsolve/journal.md; S=~/orbitsolve/scoreboard.md; PY=~/pypy/current/bin/pypy3
POOLS=""; for p in pair3 p8s10 p9 c12x eg8; do POOLS="$POOLS --base $HOME/orbitsolve/repo/pools/$p.cls"; done
caffeinate -i -s -w $$ &
note() { local m="$(date '+%m-%d %H:%M') $*"; echo "== $m"; echo "$m (gpubnd-ud31n.sh)" >> $J; echo "- $m" >> $S; }
cd $G
echo "== waiting for build.sh $(date '+%m-%d %H:%M')"
until grep -q "^done" $B 2>/dev/null; do sleep 60; done
for s in "exp 1ud certcheck: PASS" "exp 2ud certcheck: PASS" "expansion deterministic"; do
  grep -q "^$s" $B || { note "UD 31 (P 69 run) not started: build.log lacks '$s'"; exit 1; }
done
M=""; L=""; set -- a "--stage-acts 4" b "--stage-acts 5" h "--stage-acts 4 --prop 10 $POOLS" i "--stage-acts 5 --prop 10 $POOLS" j "--stage-acts 4 --prop 10 $POOLS --deep 2 --deepprop 6 --batch 32" k "--stage-acts 4 --prop 10 $POOLS --slack 7 --deep 3 --deepprop 8 --batch 32"
while [ $# -gt 0 ]; do
  i=$1; spec=$2; shift 2
  if [[ $i < $FROM ]]; then M="$M $G/${P}$i.txt.zst $G/${P}$i.left"; L=$G/${P}$i.left; continue; fi
  if [ $i != a ]; then [ -s $L ] || break; ONLY="--only $L"; else ONLY=""; fi
  echo "== $i: ${spec%% --base*} $(date '+%m-%d %H:%M')"
  /usr/bin/time -l $T/gpuboundx.p2 $Z/none..aUbU $Z/aUbU..aDbD $X --threads $TH $spec $ONLY --used-acts $G/${P}$i.acts --out $G/${P}$i.txt.zst --left $G/${P}$i.left > $G/${P}$i.out 2> $G/${P}$i.err
  [ $? -eq 0 ] && grep -q "^classes:" $G/${P}$i.err || { note "UD 31 (P 69 run) pass $i failed: $(grep -v '^ ' $G/${P}$i.err | tail -1)"; exit 1; }
  note "UD 31 (P 69 run) pass $i (${spec%% --base*}$([ "${spec#*--base}" != "$spec" ] && echo ' + pools')): $(grep '^classes:' $G/${P}$i.err | cut -d';' -f1); $(grep 'real' $G/${P}$i.err | awk '{print $1}') s, peak $(grep 'peak memory' $G/${P}$i.err | awk '{printf "%.1f GB", $1/1e9}')"
  M="$M $G/${P}$i.txt.zst $G/${P}$i.left"; L=$G/${P}$i.left
done
if [ -s $L ]; then note "UD 31 (P 69 run): $(wc -l < $L) classes not covered ($L)"; exit 0; fi
M=${M% *}
note "UD 31 (P 69 run) covered; merge and check"
$PY $T/mergeN.py $G/${P}m.txt.zst $M > $G/${P}m.merge 2>&1 || { note "UD 31 (P 69 run): merge failed: $(tail -1 $G/${P}m.merge)"; exit 1; }
/usr/bin/time -l $T/gpubound.zst $Z/none..aUbU $Z/aUbU..aDbD $G/${P}m.txt.zst $X --keep ud --threads $TH --cpu-sample 5000 --reorder 6 --reorder-iters 3 --k1 8 > $G/${P}m.chk 2> $G/${P}m.chk.err
if grep -q "^PASS" $G/${P}m.chk; then
  note "**UD 31 PASS** (P 69 run, gpubound --keep ud on the obl23pair-axis-2026-11-30 expansion): $(grep '^blocks:' $G/${P}m.chk | sed 's/(0 bad lines.*side effects); //'); $(grep '^A states' $G/${P}m.chk); $(grep '^CPU sample' $G/${P}m.chk | cut -d'(' -f1)"
else
  note "UD 31 (P 69 run) check did not PASS: $(grep -E '^FAIL|^blocks|^A states' $G/${P}m.chk | tr '\n' ' ')"
fi

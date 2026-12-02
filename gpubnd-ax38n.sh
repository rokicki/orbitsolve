#!/bin/bash
# gpubnd-ax38n.sh (2026-12-02): AX 38 boundary run for the P 69 proof (with UD 31 PASS 12-02 06:09) on the tables
#   certsolve plays: the expansion (repo certsolve --expand) of the small form of obl23pair-axis-2026-11-30
#   (3ax f15, 4op f8; the expansion's lines differ from the full form's, same length counts in 3ax).
#   Same recipe as ax38.sh / ax38b.sh (the 11-05..08 AX 38 run): broad pass --prop 8 --deep 2, then --only passes
#   b..h on the previous pass's left classes; merge (mergeN.py); gpuaxbcheck --cpu-sample 5000.  Same binaries
#   (devtools/gpu/gpuaxbx, gpuaxbcheck).  Every pass writes .txt.zst.  Outputs /var/tmp/orbitsolve/ax38n;
#   notes to journal.md + scoreboard.md.  gpubnd-ax38n.sh FROM: start at pass FROM (earlier passes' files kept).
X=38; P=g38n; FROM=${1:-a}
G=/var/tmp/orbitsolve/ax38n; Z=/var/tmp/orbitsolve/cert1130/exp/stages; T=~/orbitsolve/devtools/gpu; TH=16
J=~/orbitsolve/journal.md; S=~/orbitsolve/scoreboard.md; PY=~/pypy/current/bin/pypy3
POOLS=""; for p in pair3 p8s10 p9 c12x eg8; do POOLS="$POOLS --base $HOME/orbitsolve/repo/pools/$p.cls"; done
caffeinate -i -s -w $$ &
note() { local m="$(date '+%m-%d %H:%M') $*"; echo "== $m"; echo "$m (gpubnd-ax38n.sh)" >> $J; echo "- $m" >> $S; }
mkdir -p $G; cd $G
M=""; L=""
set -- a "--prop 8 --deep 2" \
       b "--prop 10 --slack 4 --deep 4 --deepprop 8" c "--prop 10 --slack 4 --deep 4" d "--prop 10 --slack 5 --deep 5" \
       e "--prop 11 --slack 6 --deep 6" f "--prop 11 --slack 7 --deep 7 --deepprop 9" \
       g "--prop 12 --slack 7 --deep 7 --deepprop 9" h "--prop 12 --slack 8 --deep 8 --deepprop 10"
while [ $# -gt 0 ]; do
  i=$1; spec=$2; shift 2
  if [[ $i < $FROM ]]; then M="$M $G/${P}$i.txt.zst $G/${P}$i.left"; L=$G/${P}$i.left; continue; fi
  if [ $i != a ]; then [ -s $L ] || break; ONLY="--only $L"; else ONLY=""; fi
  echo "== $i: $spec $(date '+%m-%d %H:%M')"
  /usr/bin/time -l $T/gpuaxbx $Z/3ax $Z/4op $X $spec --threads $TH $ONLY --out $G/${P}$i.txt.zst --left $G/${P}$i.left $POOLS > $G/${P}$i.out 2> $G/${P}$i.err
  [ $? -eq 0 ] && grep -q "^classes:" $G/${P}$i.err || { note "AX 38 (P 69 run) pass $i failed: $(grep -v '^ ' $G/${P}$i.err | tail -1)"; exit 1; }
  note "AX 38 (P 69 run) pass $i ($spec): $(grep '^classes:' $G/${P}$i.err | cut -d';' -f1); $(grep 'real' $G/${P}$i.err | awk '{print $1}') s, peak $(grep 'peak memory' $G/${P}$i.err | awk '{printf "%.1f GB", $1/1e9}')"
  M="$M $G/${P}$i.txt.zst $G/${P}$i.left"; L=$G/${P}$i.left
done
if [ -s $L ]; then note "AX 38 (P 69 run): $(wc -l < $L) classes not covered after every pass ($L)"; exit 0; fi
note "AX 38 (P 69 run) covered (all classes); merge and check"
$PY $T/mergeN.py $G/${P}m.txt.zst ${M% *} > $G/${P}m.merge 2>&1 || { note "AX 38 (P 69 run): merge failed: $(tail -1 $G/${P}m.merge)"; exit 1; }
/usr/bin/time -l $T/gpuaxbcheck $Z/3ax $Z/4op $G/${P}m.txt.zst $X --threads $TH --cpu-sample 5000 > $G/${P}m.chk 2> $G/${P}m.chk.err
if grep -q "^PASS" $G/${P}m.chk; then
  note "**AX 38 PASS** (P 69 run, gpuaxbcheck on the obl23pair-axis-2026-11-30 expansion): $(grep '^blocks:' $G/${P}m.chk | sed 's/(0 bad lines.*side effects); //'); $(grep '^3ax states' $G/${P}m.chk); $(grep '^CPU sample' $G/${P}m.chk | cut -d'(' -f1) => with UD 31 PASS (12-02 06:09): P <= 69"
else
  note "AX 38 (P 69 run) check did not PASS: $(grep -E '^FAIL|^blocks' $G/${P}m.chk | tr '\n' ' ')"
fi

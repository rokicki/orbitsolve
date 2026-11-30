#!/bin/bash
# build.sh (2026-11-30): P 79 certificate obl23pair-axis-2026-11-30 (1ud f110, 2ud f113, 3ax f15, 4op f8):
#   1. the eight checks of the full form (certcheck/axcheck + independent udindcheck/axindcheck)
#   2. small form (smallcert.py) -> $W/small/oblique/stages
#   3. certsolve --expand of the small form, twice (must be identical: the boundary run uses this expansion)
#   4. certcheck/axcheck of the expansion
# Logs next to this script; summary on stdout.
set -u
W=/var/tmp/orbitsolve/cert1130; C=$W/obl23pair-axis-2026-11-30; T=~/orbitsolve/devtools; L=$(cd "$(dirname "$0")" && pwd)
CS=~/orbitsolve/repo/bin/certsolve
export PATH=~/pypy/current/bin:$PATH
echo "start $(date '+%m-%d %H:%M')"
cd $C
$T/certcheck stages/none..aUbU --keep ud > $L/1ud.chk 2>&1; echo "1ud certcheck: $(tail -1 $L/1ud.chk)"
$T/certcheck stages/aUbU..aDbD --keep ud > $L/2ud.chk 2>&1; echo "2ud certcheck: $(tail -1 $L/2ud.chk)"
$T/axcheck 3ax stages/3ax > $L/3ax.chk 2>&1; echo "3ax axcheck: $(tail -1 $L/3ax.chk)"
$T/axcheck 4op stages/4op > $L/4op.chk 2>&1; echo "4op axcheck: $(tail -1 $L/4op.chk)"
pypy3 $T/udindcheck.py 1ud stages/none..aUbU 12 > $L/ind-1ud.chk 2>&1; echo "1ud udindcheck rc=$?: $(tail -1 $L/ind-1ud.chk)"
pypy3 $T/udindcheck.py 2ud stages/aUbU..aDbD 12 > $L/ind-2ud.chk 2>&1; echo "2ud udindcheck rc=$?: $(tail -1 $L/ind-2ud.chk)"
pypy3 $T/axindcheck.py 3ax stages/3ax 12 > $L/ind-3ax.chk 2>&1; echo "3ax axindcheck rc=$?: $(tail -1 $L/ind-3ax.chk)"
pypy3 $T/axindcheck.py 4op stages/4op 12 > $L/ind-4op.chk 2>&1; echo "4op axindcheck rc=$?: $(tail -1 $L/ind-4op.chk)"
echo "full-form checks done $(date '+%m-%d %H:%M')"
S=$W/small/oblique/stages; mkdir -p $S
for p in "1ud none..aUbU" "2ud aUbU..aDbD" "3ax 3ax" "4op 4op"; do set -- $p
  pypy3 $T/smallcert.py $1 stages/$2 $S/$2 12 > $L/small-$1.log 2>&1; echo "small $1 rc=$?: $(tail -1 $L/small-$1.log)"
done
du -sh $W/small
for e in exp exp2; do rm -rf $W/$e
  $CS 6 -D $W/small --expand $W/$e --nopersist > $L/$e.log 2>&1; echo "$e rc=$?: $(tail -1 $L/$e.log)"
done
diff -rq $W/exp/stages $W/exp2/stages > $L/expdiff.log 2>&1 && echo "expansion deterministic: identical twice" || echo "EXPANSIONS DIFFER (see expdiff.log)"
cd $W/exp
$T/certcheck stages/none..aUbU --keep ud > $L/exp-1ud.chk 2>&1; echo "exp 1ud certcheck: $(tail -1 $L/exp-1ud.chk)"
$T/certcheck stages/aUbU..aDbD --keep ud > $L/exp-2ud.chk 2>&1; echo "exp 2ud certcheck: $(tail -1 $L/exp-2ud.chk)"
$T/axcheck 3ax stages/3ax > $L/exp-3ax.chk 2>&1; echo "exp 3ax axcheck: $(tail -1 $L/exp-3ax.chk)"
$T/axcheck 4op stages/4op > $L/exp-4op.chk 2>&1; echo "exp 4op axcheck: $(tail -1 $L/exp-4op.chk)"
echo "done $(date '+%m-%d %H:%M')"

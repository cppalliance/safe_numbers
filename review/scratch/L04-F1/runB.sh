#!/bin/sh
S=review/scratch/L04-F1
for k in "$@"; do
  ( start=$(date +%s); if review/harness/bin/sn-cxx gcc-O2 $S/diffB.cpp -o $S/bin/diffB_$k -std=c++26 -DSN_B=$k -fconstexpr-ops-limit=100000000000 -fconstexpr-loop-limit=100000000 > $S/logs/B_$k.log 2>&1; then $S/bin/diffB_$k >> $S/logs/B_$k.log 2>&1; echo "B $k rc=$? ($(($(date +%s)-start))s) $(tail -1 $S/logs/B_$k.log)"; else echo "BUILD-FAIL B $k ($(($(date +%s)-start))s): $(grep -m1 'error' $S/logs/B_$k.log | cut -c1-200)"; fi ) &
done
wait

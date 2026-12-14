#!/bin/sh
# runset2.sh <config>: the second (larger, division-heavy) input set for the wide types
cfg=$1
S=review/scratch/L04-F1
n=0
for spec in "u64 64 0" "i64 64 1" "u128 128 0" "i128 128 1" "u32 32 0" "i32 32 1"; do
  set -- $spec
  for g in 1 3 5 7 8 9; do
    SN_TAG=_set2 $S/build1.sh $cfg $1 $2 $3 $g "-DSN_INPUTS=\"inc2/inc/inputs_$1.inc\"" &
    n=$((n+1))
    if [ $((n % 6)) -eq 0 ]; then wait; fi
  done
done
wait

#!/bin/sh
# runall.sh <config> [extra flags...]: every family and group for one config, 10 jobs at a time
cfg=$1; shift
S=review/scratch/L04-F1
jobs=""
n=0
for spec in "u8 8 0" "u16 16 0" "u32 32 0" "u64 64 0" "u128 128 0" "i8 8 1" "i16 16 1" "i32 32 1" "i64 64 1" "i128 128 1"; do
  set -- $spec "$@"
  fam=$1; bits=$2; sg=$3; shift 3
  for g in 1 2 3 4 5 6 7 8 9 10 11 12; do
    $S/build1_26.sh $cfg $fam $bits $sg $g "$@" &
    n=$((n+1))
    if [ $((n % 10)) -eq 0 ]; then wait; fi
  done
done
wait

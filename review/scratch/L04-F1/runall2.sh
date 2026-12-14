#!/bin/sh
cfg=$1; shift
S=review/scratch/L04-F1
for spec in "u8 8 0" "u16 16 0" "u32 32 0" "u64 64 0" "u128 128 0" "i8 8 1" "i16 16 1" "i32 32 1" "i64 64 1" "i128 128 1"; do
  set -- $spec "$@"
  fam=$1; bits=$2; sg=$3; shift 3
  $S/build2.sh $cfg $fam $bits $sg "$@" &
done
wait

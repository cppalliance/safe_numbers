#!/bin/sh
cfg=$1
S=review/scratch/L04-F1
case $cfg in
  gcc*) lim="-fconstexpr-ops-limit=100000000000 -fconstexpr-loop-limit=100000000" ;;
  *) lim="-fconstexpr-steps=4294967295" ;;
esac
for spec in "u8 8 0" "u16 16 0" "u32 32 0" "u64 64 0" "i8 8 1" "i16 16 1" "i32 32 1" "i64 64 1"; do
  set -- $spec
  ( if review/harness/bin/sn-cxx $cfg $S/diffS.cpp -o $S/bin/diffS_${cfg}_$1 -I $S -DSN_FAM=$1 -DSN_BITS=$2 -DSN_SIGNED=$3 "-DSN_INPUTS=\"inc/inputs_$1.inc\"" $lim > $S/logs/S_${cfg}_$1.log 2>&1; then $S/bin/diffS_${cfg}_$1 >> $S/logs/S_${cfg}_$1.log 2>&1; echo "S $cfg $1 rc=$? $(tail -1 $S/logs/S_${cfg}_$1.log)"; else echo "BUILD-FAIL S $cfg $1"; fi ) &
done
wait

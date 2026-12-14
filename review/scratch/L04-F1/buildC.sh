#!/bin/sh
cfg=$1; fam=$2; bits=$3; sg=$4; shift 4
S=review/scratch/L04-F1
out=$S/bin/diffC_${cfg}_${fam}
log=$S/logs/C_${cfg}_${fam}.log
case $cfg in
  gcc*) lim="-fconstexpr-ops-limit=100000000000 -fconstexpr-loop-limit=100000000" ;;
  *) lim="-fconstexpr-steps=4294967295" ;;
esac
start=$(date +%s)
if ! review/harness/bin/sn-cxx $cfg $S/diffC.cpp -o $out -I $S -DSN_FAM=$fam -DSN_BITS=$bits -DSN_SIGNED=$sg "-DSN_INPUTS=\"inc/inputs_${fam}.inc\"" $lim $SN_CFLAGS "$@" > $log 2>&1; then
  echo "BUILD-FAIL C $cfg $fam ($(($(date +%s)-start))s) see $log"; exit 2
fi
mid=$(date +%s)
$out >> $log 2>&1; rc=$?
echo "C $cfg $fam rc=$rc build=$((mid-start))s run=$(($(date +%s)-mid))s $(tail -1 $log)"

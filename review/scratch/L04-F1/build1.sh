#!/bin/sh
# build1.sh <config> <fam> <bits> <signed> <group> [extra flags...]: builds and runs one differential TU
cfg=$1; fam=$2; bits=$3; sg=$4; grp=$5; shift 5
S=review/scratch/L04-F1
out=$S/bin/diff_${cfg}_${fam}_g${grp}${SN_TAG}
log=$S/logs/${cfg}_${fam}_g${grp}${SN_TAG}.log
mkdir -p $S/logs
case $cfg in
  gcc*) lim="-fconstexpr-ops-limit=100000000000 -fconstexpr-loop-limit=100000000" ;;
  *) lim="-fconstexpr-steps=4294967295" ;;
esac
start=$(date +%s)
if ! review/harness/bin/sn-cxx $cfg $S/diff.cpp -o $out -I $S -DSN_FAM=$fam -DSN_BITS=$bits -DSN_SIGNED=$sg -DSN_GROUP=$grp "-DSN_INPUTS=\"inc/inputs_${fam}.inc\"" $lim "$@" > $log 2>&1; then
  echo "BUILD-FAIL $cfg $fam g$grp ($(($(date +%s)-start))s) see $log"; exit 2
fi
mid=$(date +%s)
$out >> $log 2>&1; rc=$?
echo "$cfg $fam g$grp rc=$rc build=$((mid-start))s run=$(($(date +%s)-mid))s $(tail -1 $log)"

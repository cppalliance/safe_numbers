#!/bin/sh
# Runs inside a container. xrun.sh <tag> <compiler> <fam> <bits> <signed> <group> <src> [flags...]
# Builds one differential TU with the container's compiler and runs it; log to /out.
tag=$1; cxx=$2; fam=$3; bits=$4; sg=$5; grp=$6; src=$7; shift 7
R=/Users/mattborland/Documents/boost/libs/safe_numbers
S=$R/review/scratch/L04-F1
B=/Users/mattborland/Documents/boost
log=/out/${tag}_${src}_${fam}_g${grp}.log
bin=/tmp/${tag}_${src}_${fam}_g${grp}
case $cxx in
  *clang*) lim="-fconstexpr-steps=4294967295" ;;
  *) lim="-fconstexpr-ops-limit=100000000000 -fconstexpr-loop-limit=100000000" ;;
esac
inp="inc/inputs_${fam}.inc"
if [ -n "$SN_SET2" ]; then inp="inc2/inc/inputs_${fam}.inc"; fi
start=$(date +%s)
if ! $cxx -std=c++20 -O2 -w -ffp-contract=off -pthread -I $R/include -I $R/review/harness -I $B -I $S $S/$src.cpp -o $bin \
    -DSN_FAM=$fam -DSN_BITS=$bits -DSN_SIGNED=$sg -DSN_GROUP=$grp "-DSN_INPUTS=\"$inp\"" $lim "$@" > $log 2>&1; then
  echo "BUILD-FAIL $tag $src $fam g$grp ($(($(date +%s)-start))s)"; exit 2
fi
mid=$(date +%s)
$bin >> $log 2>&1; rc=$?
rm -f $bin
echo "$tag $src $fam g$grp rc=$rc build=$((mid-start))s run=$(($(date +%s)-mid))s $(tail -1 $log)"

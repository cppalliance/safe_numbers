#!/bin/sh
# Runs inside the x86-64 container: the TUs the first pass lost to the memory limit, then the
# division-heavy second input set for the wide types. Two jobs at a time.
X=/Users/mattborland/Documents/boost/libs/safe_numbers/review/scratch/L04-F1/xrun.sh
sh $X x64gcc g++ u128 128 0 11 diff &
sh $X x64gcc g++ u128 128 0 0 diff2 &
wait
sh $X x64gcc g++ i128 128 1 5 diff &
wait
for spec in "u64 64 0" "i64 64 1" "u128 128 0" "i128 128 1"; do
  set -- $spec
  SN_SET2=1 sh $X x64gccS2 g++ $1 $2 $3 1 diff &
  SN_SET2=1 sh $X x64gccS2 g++ $1 $2 $3 9 diff &
  wait
  SN_SET2=1 sh $X x64gccS2 g++ $1 $2 $3 3 diff &
  SN_SET2=1 sh $X x64gccS2 g++ $1 $2 $3 5 diff &
  wait
done
echo "xfix done"

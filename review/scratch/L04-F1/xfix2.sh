#!/bin/sh
# Runs inside the x86-64 container: remaining clang work for the wide types, two jobs at a time.
X=/Users/mattborland/Documents/boost/libs/safe_numbers/review/scratch/L04-F1/xrun.sh
sh $X x64clang clang++ i128 128 1 8 diff &
sh $X x64clang clang++ i128 128 1 9 diff &
wait
sh $X x64clang clang++ i128 128 1 0 diff2 &
sh $X x64clang clang++ i128 128 1 13 diff &
wait
sh $X x64clang clang++ i128 128 1 14 diff &
sh $X x64clang clang++ i128 128 1 15 diff &
wait
for spec in "u128 128 0" "i128 128 1" "u64 64 0" "i64 64 1"; do
  set -- $spec
  SN_SET2=1 sh $X x64clangS2 clang++ $1 $2 $3 1 diff &
  SN_SET2=1 sh $X x64clangS2 clang++ $1 $2 $3 9 diff &
  wait
done
echo "xfix2 done"

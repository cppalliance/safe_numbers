#!/bin/sh
# Runs inside the i386 container (no __int128): wide types first, two jobs at a time.
X=/Users/mattborland/Documents/boost/libs/safe_numbers/review/scratch/L04-F1/xrun.sh
for g in 1 9 8 11 3 5; do
  sh $X i386gcc g++ u128 128 0 $g diff &
  sh $X i386gcc g++ i128 128 1 $g diff &
  wait
  sh $X i386gcc g++ u64 64 0 $g diff &
  sh $X i386gcc g++ i64 64 1 $g diff &
  wait
done
sh $X i386gcc g++ u32 32 0 1 diff &
sh $X i386gcc g++ i32 32 1 1 diff &
wait
sh $X i386gcc g++ u16 16 0 1 diff &
sh $X i386gcc g++ i16 16 1 1 diff &
wait
sh $X i386gcc g++ u128 128 0 0 diff2 &
sh $X i386gcc g++ u64 64 0 0 diff2 &
wait
echo "xi386 done"

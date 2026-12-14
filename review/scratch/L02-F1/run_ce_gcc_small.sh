#!/bin/sh
# GCC side of the constexpr differential: many small TUs (32 chunks x 256 pairs each).
# Usage: run_ce_gcc_small.sh <first seed> <last seed>   (run from the repo root)
S=review/scratch/L02-F1
for seed in $(seq $1 $2); do
  for sg in 0 1; do
    for nb in 0 1; do
      extra=""; tag="b"
      if [ $nb = 1 ]; then extra="-DBOOST_INT128_NO_BUILTIN_INT128"; tag="nb"; fi
      ( review/harness/bin/sn-cxx gcc-O2 $S/ce.cpp -o $S/bin/ce-gcc-$sg-$tag-$seed -DSN_SEED=$seed -DSN_SIGNED=$sg -DSN_CHUNKS=32 -DSN_PAIRS=256 -fconstexpr-ops-limit=100000000000 -fconstexpr-loop-limit=100000000 $extra > $S/out/ce-gcc-$sg-$tag-$seed.txt 2>&1 && $S/bin/ce-gcc-$sg-$tag-$seed >> $S/out/ce-gcc-$sg-$tag-$seed.txt 2>&1; echo "rc=$?" >> $S/out/ce-gcc-$sg-$tag-$seed.txt ) &
    done
  done
  wait
done

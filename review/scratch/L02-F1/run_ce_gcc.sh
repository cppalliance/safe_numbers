#!/bin/sh
# GCC side of the constexpr differential with small chunks (GCC is superlinear in pairs per chunk).
S=review/scratch/L02-F1
lo=$1; hi=$2
for seed in $(seq $lo $hi); do
  for sg in 0 1; do
    for nb in 0 1; do
      extra=""; tag="b"
      if [ $nb = 1 ]; then extra="-DBOOST_INT128_NO_BUILTIN_INT128"; tag="nb"; fi
      ( review/harness/bin/sn-cxx gcc-O2 $S/ce.cpp -o $S/bin/ce-gcc-$sg-$tag-$seed -DSN_SEED=$seed -DSN_SIGNED=$sg -DSN_CHUNKS=512 -DSN_PAIRS=256 -fconstexpr-ops-limit=100000000000 -fconstexpr-loop-limit=100000000 $extra > $S/out/ce-gcc-$sg-$tag-$seed.txt 2>&1 && $S/bin/ce-gcc-$sg-$tag-$seed >> $S/out/ce-gcc-$sg-$tag-$seed.txt 2>&1; echo "rc=$?" >> $S/out/ce-gcc-$sg-$tag-$seed.txt ) &
    done
  done
done
wait

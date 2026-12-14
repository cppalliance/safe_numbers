#!/bin/sh
# Builds and runs the constexpr differential for seeds $1..$2 (run from the repo root).
S=review/scratch/L02-F1
lo=$1; hi=$2
for seed in $(seq $lo $hi); do
  for sg in 0 1; do
    for nb in 0 1; do
      extra=""; tag="b"
      if [ $nb = 1 ]; then extra="-DBOOST_INT128_NO_BUILTIN_INT128"; tag="nb"; fi
      ( review/harness/bin/sn-cxx gcc-O2 $S/ce.cpp -o $S/bin/ce-gcc-$sg-$tag-$seed -DSN_SEED=$seed -DSN_SIGNED=$sg -DSN_CHUNKS=128 -DSN_PAIRS=1024 -fconstexpr-ops-limit=100000000000 -fconstexpr-loop-limit=100000000 $extra > $S/out/ce-gcc-$sg-$tag-$seed.txt 2>&1 && $S/bin/ce-gcc-$sg-$tag-$seed >> $S/out/ce-gcc-$sg-$tag-$seed.txt 2>&1; echo "rc=$?" >> $S/out/ce-gcc-$sg-$tag-$seed.txt ) &
      ( review/harness/bin/sn-cxx clang-O2 $S/ce.cpp -o $S/bin/ce-clang-$sg-$tag-$seed -DSN_SEED=$seed -DSN_SIGNED=$sg -DSN_CHUNKS=128 -DSN_PAIRS=1024 -fconstexpr-steps=4000000000 $extra > $S/out/ce-clang-$sg-$tag-$seed.txt 2>&1 && $S/bin/ce-clang-$sg-$tag-$seed >> $S/out/ce-clang-$sg-$tag-$seed.txt 2>&1; echo "rc=$?" >> $S/out/ce-clang-$sg-$tag-$seed.txt ) &
    done
  done
done
wait
tail -n 3 $S/out/ce-*-*-*-*.txt | cut -c1-300

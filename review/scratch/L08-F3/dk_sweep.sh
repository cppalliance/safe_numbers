#!/bin/sh
# Usage: dk_sweep.sh <tag> <N> <group> <g++ flags...>
# group: u1 (u8 u16), u2 (u32 u64), s1 (i8 i16), s2 (i32 i64), f (f32 f64)
tag=$1; n=$2; grp=$3; shift 3
S=/Users/mattborland/Documents/boost/libs/safe_numbers/review/scratch/L08-F3
case "$grp" in
  u1) only='int_types<u8, n>("u8", rng, SWEEP_ROUNDS); int_types<u16, n>("u16", rng, SWEEP_ROUNDS);' ;;
  u2) only='int_types<u32, n>("u32", rng, SWEEP_ROUNDS); int_types<u64, n>("u64", rng, SWEEP_ROUNDS);' ;;
  s1) only='int_types<i8, n>("i8", rng, SWEEP_ROUNDS); int_types<i16, n>("i16", rng, SWEEP_ROUNDS);' ;;
  s2) only='int_types<i32, n>("i32", rng, SWEEP_ROUNDS); int_types<i64, n>("i64", rng, SWEEP_ROUNDS);' ;;
  f)  only='float_types<f32, n>("f32", rng, SWEEP_ROUNDS); float_types<f64, n>("f64", rng, SWEEP_ROUNDS);' ;;
esac
log=$S/bin/dk-sweep-$tag-$n-$grp.log
docker run --rm --network none -e ONLY="$only" -e N="$n" -e FLAGS="$*" -v /Users/mattborland/Documents/boost:/boost:ro gcc:16 bash -c '
set -e
cd /tmp
g++ $FLAGS -w -ffp-contract=off -DSWEEP_N=$N "-DSWEEP_ONLY=$ONLY" -I /boost/libs/safe_numbers/include -I /boost/libs/safe_numbers/review/harness -I /boost /boost/libs/safe_numbers/review/scratch/L08-F3/sweep.cpp -o /tmp/prog
/tmp/prog
' > "$log" 2>&1
echo "$tag N=$n $grp rc=$? $(tail -1 "$log" | cut -c1-200)"

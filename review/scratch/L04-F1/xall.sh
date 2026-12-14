#!/bin/sh
# Runs inside a container. xall.sh <tag> <compiler> <jobs> [what]: all families for diff (groups 1 to 15),
# diff2 and diffC with the container's compiler, <jobs> at a time. Prints only failures and a summary.
tag=$1; cxx=$2; jobs=$3; what=${4:-all}
X=/Users/mattborland/Documents/boost/libs/safe_numbers/review/scratch/L04-F1/xrun.sh
n=0
run() {
  sh $X "$@" | grep -v ' rc=0 ' &
  n=$((n+1))
  if [ $((n % jobs)) -eq 0 ]; then wait; fi
}
for spec in "u64 64 0" "i64 64 1" "u128 128 0" "i128 128 1" "u32 32 0" "i32 32 1" "u16 16 0" "i16 16 1" "u8 8 0" "i8 8 1"; do
  set -- $spec
  fam=$1; bits=$2; sg=$3
  if [ "$what" = all ] || [ "$what" = diff ]; then
    for g in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do
      run $tag $cxx $fam $bits $sg $g diff
    done
  fi
  if [ "$what" = all ] || [ "$what" = util ]; then
    run $tag $cxx $fam $bits $sg 0 diff2
    run $tag $cxx $fam $bits $sg 0 diffC -DSN_SKIP_BASE2_FULL
  fi
done
wait
echo "$tag done: logs=$(ls /out | grep -c "^${tag}_") cases=$(cat /out/${tag}_*.log | grep -h '^TOTAL' | awk '{split($2,a,"="); c+=a[2]} END {print c}') mismatch_lines=$(cat /out/${tag}_*.log | grep -c 'MISMATCH\|ROUNDTRIP')"

#!/bin/sh
# Builds and runs simd_diff.cpp for one (config, bits, signed, policy, lanes). Run from the repo root.
cfg=$1; bits=$2; sg=$3; pol=$4; n=$5
out=/tmp/l04f2/simd_${cfg}_${bits}_${sg}_${pol}_${n}${SN_TAG}
extra=""
case "$cfg" in
  gcc*|simd-array) extra="-fconstexpr-ops-limit=4000000000 -fconstexpr-loop-limit=100000000" ;;
  clang*) extra="-fconstexpr-steps=2000000000" ;;
esac
if ! review/harness/bin/sn-cxx "$cfg" review/scratch/L04-F2/simd_diff.cpp -o "$out" -DSN_BITS=$bits -DSN_SIGNED=$sg -DSN_POL=$pol -DSN_N=$n $extra $SN_EXTRA > "$out.build.log" 2>&1; then
  echo "BUILD-FAIL $cfg bits $bits signed $sg policy $pol lanes $n (see $out.build.log)"
  exit 2
fi
"$out" > "$out.run.log" 2>&1
rc=$?
echo "$cfg rc=$rc $(tail -1 "$out.run.log")"

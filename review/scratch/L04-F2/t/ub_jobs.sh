#!/bin/sh
# gcc-ubsan / clang-ubsan rebuilds of the differentials
cd /Users/mattborland/Documents/boost/libs/safe_numbers
cfg=$1; shift
name=$1; shift
src=$1; shift
out=/tmp/l04f2/ub_${cfg}_$name
extra="-fconstexpr-ops-limit=4000000000 -fconstexpr-loop-limit=100000000"
case "$cfg" in clang*) extra="-fconstexpr-steps=2000000000" ;; esac
if ! review/harness/bin/sn-cxx $cfg "$src" -o "$out" $extra "$@" > "$out.build.log" 2>&1; then
  echo "BUILD-FAIL $cfg $name: $(grep -m3 -E 'error|note' "$out.build.log" | cut -c1-300)"
  exit 0
fi
"$out" > "$out.run.log" 2>&1
echo "$cfg $name rc=$? $(tail -1 "$out.run.log")"

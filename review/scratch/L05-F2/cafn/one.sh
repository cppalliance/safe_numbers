#!/bin/sh
# usage: one.sh <config> <src.cpp> [flags]: prints BUILT / diag / OTHER and the case name
cfg=$1; f=$2; shift 2
b=$(basename "$f" .cpp); d=$(dirname "$f")
if review/harness/bin/sn-cxx "$cfg" "$f" -o "$d/$b.bin" "$@" > "$d/$b.log" 2>&1; then
    echo "BUILT $b"
elif grep -q "_compile_assert_fail" "$d/$b.log"; then
    echo "diag $b"
else
    echo "OTHER $b"
fi
rm -f "$d/$b.bin"

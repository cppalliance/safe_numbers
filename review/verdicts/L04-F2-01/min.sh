#!/bin/sh
# Validator driver for min.cpp. Run from the repo root: min.sh <config>
# Exit 0: constant-evaluation diagnostic carries the runtime text; 1: it does not; 2: setup.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L04-F2-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
cxx=review/harness/bin/sn-cxx

for n in 1 2 3; do
    if "$cxx" "$cfg" "$dir/min.cpp" -o "$out/ce$n" -DMIN_CE=$n > "$out/ce$n.log" 2>&1; then
        echo "SETUP: MIN_CE=$n built"; exit 2
    fi
    grep -q 'constant expression' "$out/ce$n.log" || { echo "SETUP: MIN_CE=$n failed for another reason"; cat "$out/ce$n.log"; exit 2; }
done

"$cxx" "$cfg" "$dir/min.cpp" -o "$out/rt" || exit 2
"$out/rt" || { echo "SETUP: runtime text is not the table text (rc=$?)"; exit 2; }

# Control: the addition diagnostic carries the runtime text with the type name
grep -q '"Overflow detected in u8 addition"' "$out/ce3.log" || { echo "SETUP: control text missing"; exit 2; }

rc=0
if ! grep -q '"Unsigned u8 division by zero"' "$out/ce1.log"; then
    echo "VIOLATION: constexpr u8 / 0 diagnostic lacks \"Unsigned u8 division by zero\"; throw line:"
    grep -n 'throw std::' "$out/ce1.log"
    rc=1
fi
if ! grep -q '"Unsigned u32 modulo by zero"' "$out/ce2.log"; then
    echo "VIOLATION: constexpr u32 % 0 diagnostic lacks \"Unsigned u32 modulo by zero\"; throw line:"
    grep -n 'throw std::' "$out/ce2.log"
    rc=1
fi
if [ -n "${MIN_KEEP:-}" ]; then
    cp "$out"/ce*.log "$MIN_KEEP"/ 2>/dev/null
fi
exit $rc

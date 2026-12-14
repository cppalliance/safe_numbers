#!/bin/sh
# Validator's reproduction of L06-F3-02. Run from the repo root:
#   review/verdicts/L06-F3-02/run.sh <config> [extra compiler flags...]
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
# Steps: (1) premise without the library, (2) constant-evaluation controls, (3) constant
# evaluation of the float conversion, (4) runtime control, (5) runtime float conversion.
cfg=${1:-gcc-O2}
[ $# -ge 1 ] && shift
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L06-F3-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
cxx="review/harness/bin/sn-cxx $cfg"
bad=0

# (1) premise
$cxx "$dir/premise.cpp" -o "$out/pc" -DPREMISE_CONTROL "$@" > "$out/pc.log" 2>&1 || { echo "setup: premise control does not compile"; cat "$out/pc.log"; exit 2; }
if $cxx "$dir/premise.cpp" -o "$out/p" "$@" > "$out/p.log" 2>&1; then
    echo "premise: static_cast<long long>(FLT_MAX) accepted as a constant expression (unexpected)"
else
    echo "premise: static_cast<long long>(FLT_MAX) rejected in constant evaluation:"
    grep -m 2 -E 'error:|note:' "$out/p.log" | cut -c1-200 | sed 's/^/    /'
fi

# (2) constant-evaluation controls
for t in std::int32_t double; do
    $cxx "$dir/min.cpp" -o "$out/ctc" -DMIN_CT "-DMIN_TARGET=$t" "$@" > "$out/ctc.log" 2>&1 || { echo "setup: constant conversion to $t does not compile"; cat "$out/ctc.log"; exit 2; }
    echo "constant evaluation, target $t: accepted, value 5"
done

# (3) constant evaluation of the float conversion
if $cxx "$dir/min.cpp" -o "$out/ct" -DMIN_CT "$@" > "$out/ct.log" 2>&1; then
    echo "constant evaluation, target float: accepted, value 5"
elif grep -q 'bounded_integers.hpp:759' "$out/ct.log" && grep -q -E 'outside the range of representable values|is not a constant expression' "$out/ct.log"; then
    echo "VIOLATION: constant evaluation, target float: rejected for undefined behavior in the library's range test:"
    grep -E 'bounded_integers.hpp:759' "$out/ct.log" | cut -c1-260 | sed 's/^/    /'
    bad=1
else
    echo "setup: float conversion fails to compile for another reason"; cat "$out/ct.log"; exit 2
fi

# (4) runtime control
$cxx "$dir/min.cpp" -o "$out/rtc" -DMIN_TARGET=std::int32_t "$@" > "$out/rtc.log" 2>&1 || { echo "setup: runtime control does not build"; cat "$out/rtc.log"; exit 2; }
"$out/rtc" > "$out/rtc.out" 2>&1; rc=$?
[ $rc -eq 0 ] || { echo "setup: runtime control (target std::int32_t) failed, status $rc"; cat "$out/rtc.out"; exit 2; }
echo "runtime, target std::int32_t: status 0, $(tail -n 1 "$out/rtc.out")"

# (5) runtime float conversion
$cxx "$dir/min.cpp" -o "$out/rt" "$@" > "$out/rt.log" 2>&1 || { echo "setup: runtime float build failed"; cat "$out/rt.log"; exit 2; }
"$out/rt" > "$out/rt.out" 2>&1; rc=$?
if [ $rc -eq 0 ]; then
    echo "runtime, target float: status 0, $(tail -n 1 "$out/rt.out")"
else
    echo "VIOLATION: runtime, target float: status $rc; output:"
    cut -c1-240 "$out/rt.out" | sed 's/^/    /'
    bad=1
fi
exit $bad

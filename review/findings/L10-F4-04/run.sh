#!/bin/sh
# Builds and runs the L10-F4-04 reproducer in config $1 (default gcc-O2). Run from the repo root.
# "Rejects valid code": a TU that includes <windows.h> (function-like min and max macros) before
# the library must compile (SPEC-GAP; Boost library requirements, "min() and max() macros").
# Step 1: control (-DSN_FORM=0, no macros) must build and return 0.
# Step 2: control (-DSN_FORM=2, the macros defined before the Boost dependencies) must build and
#         return 0: the dependencies are protected.
# Step 3: -DSN_FORM=1, the macros defined before <boost/safe_numbers.hpp>. A build rejected with
#         a macro-argument error inside include/boost/safe_numbers is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L10-F4-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

for ctl in 0 2; do
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control$ctl" -DSN_FORM=$ctl > "$out/log$ctl" 2>&1 || { cat "$out/log$ctl"; exit 2; }
    "$out/control$ctl" || exit 2
done

# GCC: "macro 'max' requires 2 arguments, but only 1 given" (older: 'macro "max" requires');
# Clang: "too few arguments provided to function-like macro invocation"
pattern="include/boost/safe_numbers/[a-z_/]*\.hpp:[0-9]+:[0-9]+: error: (macro .(min|max). requires 2 arguments|too few arguments provided to function-like macro invocation)"

if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe" -DSN_FORM=1 > "$out/log1" 2>&1; then
    "$out/probe" || { echo "setup problem: form 1 built but returned nonzero"; exit 2; }
    exit 0
elif grep -E -q "$pattern" "$out/log1"; then
    n=$(grep -E -c "$pattern" "$out/log1")
    first=$(grep -E -m1 "$pattern" "$out/log1" | grep -E -o "include/boost/safe_numbers/[a-z_/]*\.hpp:[0-9]+" | head -n 1)
    echo "VIOLATION: <boost/safe_numbers.hpp> does not compile after function-like min and max macros are defined (as <windows.h> does): $n macro-argument errors in the library headers, first at $first"
    exit 1
else
    cat "$out/log1"
    exit 2
fi

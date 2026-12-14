#!/bin/sh
# Builds and runs the L03-F4-05 reproducer in config $1 (default gcc-O2). Run from the repo root.
# A conversion to a target that cannot hold the value must throw, or the target must be rejected
# at compile time; it must not return another value.
# Step 1: does this compiler have _BitInt in C++? (a TU without the library). If not, nothing can be
#         converted to it: exit 0.
# Step 2: build and run the conversions. A build rejected for a conversion error also holds.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L03-F4-05.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe" -DSN_PROBE_BITINT > "$out/probe.log" 2>&1
rc=$?
if [ "$rc" -eq 2 ]; then
    cat "$out/probe.log"
    exit 2
fi
if [ "$rc" -ne 0 ]; then
    echo "this compiler has no _BitInt in C++: there is no such conversion target, contract holds"
    exit 0
fi
"$out/probe" || exit 2

if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" > "$out/build.log" 2>&1; then
    "$out/repro"
    exit $?
fi
# Only an error on a cast line of repro.cpp counts as a rejection of the conversion.
if grep -E "repro\.cpp:[0-9]+:[0-9]+: error: .*(static_cast|convert)" "$out/build.log" | grep -q "_BitInt" &&
   ! grep -E "error:" "$out/build.log" | grep -v -E "repro\.cpp:[0-9]+:[0-9]+: error: .*(static_cast|convert)" | grep -q "error:"; then
    echo "the conversions to _BitInt are rejected: contract holds"
    exit 0
fi
cat "$out/build.log"
exit 2

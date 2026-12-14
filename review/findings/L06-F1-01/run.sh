#!/bin/sh
# Builds and runs the L06-F1-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds (the TU compiles and the domain is right); 1: contract violated; 2: build or setup problem.
# This is a "rejects valid code" finding: a build failure whose diagnostic says that a safe type is
# not a structural type is the violation. Any other build failure is exit 2.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L06-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# The control (the same TU with builtin bounds) must build and pass, otherwise the setup is broken.
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -DSN_L06_F1_01_CONTROL > "$out/control.log" 2>&1
rc=$?
if [ "$rc" -ne 0 ]; then
    cat "$out/control.log"
    exit 2
fi
"$out/control" || exit 2

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" > "$out/build.log" 2>&1
rc=$?
if [ "$rc" -eq 0 ]; then
    "$out/repro"
    exit $?
fi
if [ "$rc" -eq 2 ]; then
    cat "$out/build.log"
    exit 2
fi
if grep -q "structural" "$out/build.log"; then
    echo "VIOLATION: bounded_uint<u8{0}, u8{100}> and bounded_int<i8{-40}, i8{85}> are rejected: $(grep -m1 'structural' "$out/build.log" | sed 's/^.*error: //')"
    exit 1
fi
cat "$out/build.log"
exit 2

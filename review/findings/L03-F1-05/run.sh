#!/bin/sh
# Builds and runs the L03-F1-05 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
# "Accepts ill-formed code": the bounded constructions from bool must not compile.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L03-F1-05.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# Control: u8 from bool must be rejected with the library's own message.
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -DSN_CONTROL > "$out/control.log" 2>&1
then
    echo "setup problem: the control (u8 from bool) compiled"
    exit 2
fi
if ! grep -q "Construction from bool is not allowed" "$out/control.log"
then
    cat "$out/control.log"
    exit 2
fi

# The bounded constructions from bool.
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" > "$out/build.log" 2>&1
then
    "$out/repro"
    exit $?
fi
if grep -q "bool" "$out/build.log"
then
    echo "the bounded constructions from bool are rejected: contract holds"
    exit 0
fi
cat "$out/build.log"
exit 2

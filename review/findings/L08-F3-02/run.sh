#!/bin/sh
# Builds and runs the L08-F3-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
#
# Step 1 (control): repro.cpp with -DCONTROL: the same comparisons with the unwrapped vector, and
#   the scalar element type through std::reference_wrapper. Must build and pass, else exit 2.
# Step 2: repro.cpp as is: vec compared with std::reference_wrapper<const vec>. This is a
#   "valid use is rejected" finding: a build that fails on the library's static_assert
#   "Can not perform ... between a simd::vec and a type other than its element type" (or its
#   mirror image for the wrapper on the left) is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L08-F3-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -DCONTROL > "$out/control.log" 2>&1 || { cat "$out/control.log"; echo "setup: the control does not build"; exit 2; }
"$out/control" || { echo "setup: the control fails"; exit 2; }

if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" > "$out/build.log" 2>&1; then
    "$out/repro"
    exit $?
fi

if grep -q "static assertion failed.*between a simd::vec and a type other than its element type" "$out/build.log" ||
   grep -q "static assertion failed.*between a type other than the element type and a simd::vec" "$out/build.log"; then
    grep -m 2 "static assertion failed" "$out/build.log" | cut -c1-300
    echo "VIOLATION: vec == std::cref(vec) (and != < <= > >=) does not compile: the catch-all operator template is chosen over the hidden friend and its static_assert rejects the operand"
    exit 1
fi
cat "$out/build.log"
exit 2

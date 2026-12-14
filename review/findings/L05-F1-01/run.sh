#!/bin/sh
# Builds and runs the L05-F1-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Under GCC and Clang the reproducer compiles the library's Windows intrinsic branch by
# pre-defining the detail/config.hpp include guard (see repro.cpp and claim.md); it is not an
# MSVC run.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L05-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro"

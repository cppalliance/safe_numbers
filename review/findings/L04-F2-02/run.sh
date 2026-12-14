#!/bin/sh
# Builds and runs the L04-F2-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds (or the comparison is not available in this config); 1: contract violated;
# 2: build or setup problem.
# The GCC configs build with -std=c++26 (constexpr exceptions); the others stay in C++20, where the
# text thrown in constant evaluation cannot be read by the program.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L04-F2-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
std=""
case "$cfg" in
gcc-* | simd-array) std="-std=c++26" ;;
esac
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" $std || exit 2
"$out/repro"

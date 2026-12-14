#!/bin/sh
# Builds and runs the L12-F1-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
# The reproducer needs the bit-level is_true_zero branch of float_basis.hpp:475-478, which the
# library compiles only for Intel compilers. GCC and Clang never define the selecting macro, so
# this script adds -D__INTEL_LLVM_COMPILER=20250000 (the macro icpx predefines). That selects
# the branch; it is not an Intel compiler run. Every library header is compiled unchanged.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem (also when the machine
# has no DAZ-only mode: aarch64 without FEAT_AFP, or a target that is neither aarch64 nor x86 SSE).
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L12-F1-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" -D__INTEL_LLVM_COMPILER=20250000 || exit 2
"$out/repro"

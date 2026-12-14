#!/bin/sh
# Validator: show the out-of-line conversion operator of f32 / f64 in the i686 -O0 SSE2-math build.
root=$1
v=review/verdicts/L12-F2-01
command -v objdump > /dev/null 2>&1 || { echo "no objdump in image"; exit 0; }
for cxx in g++ clang++; do
    $cxx -std=c++20 -O0 -msse2 -mfpmath=sse -ffp-contract=off -w -I include -I "$root" -c "$v/min.cpp" -o /tmp/min.o || exit 2
    echo "== $cxx -O0 -msse2 -mfpmath=sse: conversion operators (demangled) =="
    objdump -d -C --no-show-raw-insn /tmp/min.o | awk '
        /^[0-9a-f]+ <.*float_basis<.*>::operator (float|double)\(\) const>:/ { show = 1; print; next }
        /^$/ { show = 0 }
        show { print }'
done

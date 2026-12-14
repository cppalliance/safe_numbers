#!/bin/sh
# Counts NEON floating point instructions in the assembly of the L12-F2-02 reproducer (armv7 image).
root=/Users/mattborland/Documents/boost
repo=$root/libs/safe_numbers
src=$repo/review/findings/L12-F2-02/repro.cpp
docker run --rm --pull=never --network none -v "$root":"$root":ro clion/alpine-arm32/cpp-env:1.0 sh -c "
cd /tmp
count() { echo \"\$1: q-register vadd/vsub/vmul.f32: \$(grep -cE 'v(add|sub|mul)\.f32[[:space:]]+q' \$2); q-register vceq/vcgt/vcge.f32: \$(grep -cE 'vc(eq|gt|ge)\.f32[[:space:]]+q' \$2); scalar vadd/vsub/vmul.f32 on s registers: \$(grep -cE 'v(add|sub|mul)\.f32[[:space:]]+s' \$2)\"; }
clang++ -std=c++20 -O2 -w -DSN_BARE_ONLY -S $src -o bare_clang.s && { count 'clang -O2 bare' bare_clang.s; echo '--- bare_add (clang -O2):'; sed -n '/bare_add.*:\$/,/fnend/p' bare_clang.s | grep -E '^\s+(v|bx|pop|push)' | head -14; }
clang++ -std=c++20 -O2 -w -DSN_BARE_ONLY -mfpu=vfpv3-d16 -S $src -o bare_clang_vfp.s && count 'clang -O2 -mfpu=vfpv3-d16 bare' bare_clang_vfp.s
g++ -std=c++20 -O3 -mfpu=neon -w -DSN_BARE_ONLY -S $src -o bare_gcc.s && count 'gcc -O3 -mfpu=neon bare' bare_gcc.s
clang++ -std=c++20 -O2 -w -I $repo/include -I $root -S $src -o lib_clang.s && count 'clang -O2 library' lib_clang.s
clang++ -std=c++20 -O2 -fno-slp-vectorize -w -I $repo/include -I $root -S $src -o lib_clang_noslp.s && count 'clang -O2 -fno-slp-vectorize library' lib_clang_noslp.s
g++ -std=c++20 -O3 -mfpu=neon -w -I $repo/include -I $root -S $src -o lib_gcc.s && count 'gcc -O3 -mfpu=neon library' lib_gcc.s
" 2>&1 | grep -v 'WARNING: The requested'

#!/bin/sh
# Inside a container with the boost tree at /boost: valid code must build with the macro.
# valid_rt.cpp at -O1, -O2, -O3, -Os (built and run), then the 22 programs of paths.cpp at -O2 (compiled).
cd /boost/libs/safe_numbers || exit 2
cxx=g++
echo "== $($cxx --version | head -n 1) $($cxx -dumpmachine)"
F="-std=c++20 -w -I include -I review/harness -I /boost -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"
for o in -O2 -O1 -O3 -Os; do
    if $cxx $F $o review/scratch/L11-F4/h7/valid_rt.cpp -o /tmp/v 2>/tmp/ev.txt; then echo "valid_rt $o: builds; $(/tmp/v)";
    elif grep -q _compile_assert_fail /tmp/ev.txt; then echo "valid_rt $o: CA-ERROR $(grep -o 'attribute error: .*' /tmp/ev.txt | sort | uniq -c | tr '\n' ';')";
    else echo "valid_rt $o: OTHER $(grep -m1 error /tmp/ev.txt | cut -c1-200)"; fi
done
one_path() {
    n=$1
    if $cxx $F -O2 -DSN_CASE=$n -c review/scratch/L11-F4/h3/paths.cpp -o /tmp/p$n.o 2>/tmp/pe$n.txt; then echo "path $n builds";
    elif grep -q _compile_assert_fail /tmp/pe$n.txt; then echo "path $n CA-ERROR $(grep -o 'attribute error: .*' /tmp/pe$n.txt | head -n 1)";
    else echo "path $n OTHER $(grep -m1 error /tmp/pe$n.txt | cut -c1-160)"; fi
}
for n in $(seq 1 22); do one_path $n & if [ $((n % 6)) -eq 0 ]; then wait; fi; done; wait

#!/bin/sh
# Runs inside a local container with BOOST_ROOT mounted read-only at /work. Compile only (-c).
# Host side, no network:
#   docker run --rm --network none -v "$BOOST_ROOT":/work:ro <image> \
#       sh /work/libs/safe_numbers/review/verdicts/L05-F2-04/in-container.sh [compiler]
cxx=${1:-g++}
dir=/work/libs/safe_numbers/review/verdicts/L05-F2-04
inc="-I /work/libs/safe_numbers/include -I /work"
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
echo "== $cxx $($cxx -dumpfullversion) $(uname -m)"
try() {
    label=$1; shift
    if $cxx -std=c++20 -O2 -w $inc "$@" -o /tmp/m.o > /tmp/m.log 2>&1; then
        echo "$label: compiles"
    else
        msg=$(grep -o 'declared with attribute error: .*' /tmp/m.log | head -n 1)
        [ -n "$msg" ] || msg=$(grep -m 1 'error' /tmp/m.log)
        echo "$label: COMPILE ERROR ($msg)"
    fi
}
for n in 1 2 3 4; do
    try "min case$n ca" -DMIN_CASE=$n $ca -c $dir/min.cpp
    try "min case$n asan" -DMIN_CASE=$n -fsanitize=address -c $dir/min.cpp
    try "min case$n ca+asan" -DMIN_CASE=$n $ca -fsanitize=address -c $dir/min.cpp
done
for v in 2 3 4 5 6 7 8 9 10 11 12; do
    try "scope V=$v ca+asan" -DV=$v $ca -fsanitize=address -c $dir/scope.cpp
done

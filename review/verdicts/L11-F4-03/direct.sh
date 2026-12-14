#!/bin/sh
# Builds every MIN_CASE of min.cpp with the image's own g++ and no harness, for compilers that
# sn-setup does not accept (GCC before 13). Run from the repo root. No network, no pull.
#   direct.sh <image> [extra g++ flags...]
img=$1; shift
repo=$(pwd -P)
root=$(cd ../.. && pwd -P)
[ -f include/boost/safe_numbers.hpp ] || { echo "run from the safe_numbers repo root" >&2; exit 2; }
docker run --rm --pull never --network none -v "$root":"$root":ro "$img" sh -c "
    echo \"image: $img  arch: \$(uname -m)  \$(g++ --version | head -n 1)  flags: -O2 $*\"
    for c in 0 1 2 3 4 5 6 7 8; do
        if g++ -std=c++20 -O2 -w $* -I $repo/include -I $root -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DMIN_CASE=\$c $repo/review/verdicts/L11-F4-03/min.cpp -o /tmp/min\$c > /tmp/log\$c.txt 2>&1; then
            echo \"case \$c: BUILT; \$(/tmp/min\$c)\"
        elif grep -q '_compile_assert_fail' /tmp/log\$c.txt; then
            echo \"case \$c: rejected (\$(grep -o '[a-z]*signed [a-z]* [a-z ]*[a-z]' /tmp/log\$c.txt | head -n 1))\"
        else
            echo \"case \$c: failed to build for another reason: \$(grep -m 1 error /tmp/log\$c.txt)\"
        fi
    done"

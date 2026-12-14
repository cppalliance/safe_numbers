#!/bin/sh
# Runs the finding's run.sh (sn-matrix) and the minimized cases (run-min.sh) through the harness
# inside a local Linux image. Run from the repo root. No network, no pull.
#   container.sh <image> [config...]      (default configs: gcc-O0 gcc-O2 gcc-ca clang-O2)
# The Boost tree is mounted read-only; include/, review/harness, the finding and this directory
# are copied to /tmp/sn inside the container, where sn-setup runs.
img=$1; shift
cfgs=${*:-gcc-O0 gcc-O2 gcc-ca clang-O2}
repo=$(pwd -P)
root=$(cd ../.. && pwd -P)
[ -f include/boost/safe_numbers.hpp ] || { echo "run from the safe_numbers repo root" >&2; exit 2; }
docker run --rm --pull never --network none -v "$root":"$root":ro "$img" sh -c "
    mkdir -p /tmp/sn/review/findings /tmp/sn/review/verdicts && cd /tmp/sn &&
    cp -r $repo/include include &&
    cp -r $repo/review/harness review/harness &&
    cp -r $repo/review/findings/L11-F4-03 review/findings/L11-F4-03 &&
    cp -r $repo/review/verdicts/L11-F4-03 review/verdicts/L11-F4-03 &&
    export BOOST_ROOT=$root &&
    { sh review/harness/bin/sn-setup > /tmp/setup.log 2>&1 || { tail -n 30 /tmp/setup.log; exit 2; }; } &&
    echo \"image: $img  arch: \$(uname -m)\" &&
    . ./review/deps/*/env.sh &&
    echo \"gcc: \$(\$SN_GCC --version | head -n 1)\" &&
    echo \"clang: \$(\$SN_CLANG --version | head -n 1)\" &&
    echo '--- sn-matrix on the finding run.sh' &&
    { sh review/harness/bin/sn-matrix review/findings/L11-F4-03/run.sh $cfgs > /tmp/matrix.txt 2>&1; cat /tmp/matrix.txt; } &&
    logs=\$(sed -n 's/^logs: //p' /tmp/matrix.txt) &&
    for c in $cfgs; do echo \"--- \$c log\"; cat \"\$logs/\$c.log\"; done &&
    echo '--- min.cpp, macro on' &&
    for c in $cfgs; do sh review/verdicts/L11-F4-03/run-min.sh \$c; done &&
    echo '--- min.cpp, macro off (gcc-O2)' &&
    sh review/verdicts/L11-F4-03/run-min.sh gcc-O2 off &&
    echo '--- min.cpp, gcc at -O1, -O3, -Os (flags appended to gcc-O2)' &&
    for o in -O1 -O3 -Os; do echo \"flags: \$o\"; SN_MIN_FLAGS=\$o sh review/verdicts/L11-F4-03/run-min.sh gcc-O2; done &&
    echo '--- code generated for bad() in case 2 (gcc-O2, macro on)' &&
    { sh review/harness/bin/sn-cxx gcc-O2 review/verdicts/L11-F4-03/min.cpp -S -o /tmp/min2.s -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DMIN_CASE=2 2>/dev/null; sed -n '/^_Z3badv:/,/\.size.*_Z3badv/p' /tmp/min2.s | grep -v '^\s*\.\(cfi\|loc\)' | head -n 30; }"

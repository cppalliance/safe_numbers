#!/bin/sh
# Runs the L11-F4-03 reproducer through the harness inside a local Linux aarch64 container whose
# GCC is 13.3 (clion/ubuntu-arm64/cpp-env:1.0, Ubuntu 24.04). Run from the repo root.
# No network. The Boost tree is mounted read-only; include/, review/harness and this finding are
# copied to /tmp/sn inside the container, where sn-setup and sn-matrix run.
# SN_IMAGE overrides the image.
img=${SN_IMAGE:-clion/ubuntu-arm64/cpp-env:1.0}
repo=$(pwd -P)
root=$(cd ../.. && pwd -P)
[ -f include/boost/safe_numbers.hpp ] || { echo "run from the safe_numbers repo root" >&2; exit 2; }
docker run --rm --network none -v "$root":"$root":ro "$img" sh -c "
    mkdir -p /tmp/sn/review/findings && cd /tmp/sn &&
    cp -r $repo/include include &&
    cp -r $repo/review/harness review/harness &&
    cp -r $repo/review/findings/L11-F4-03 review/findings/L11-F4-03 &&
    export BOOST_ROOT=$root &&
    { sh review/harness/bin/sn-setup > /tmp/setup.log 2>&1 || { tail -n 30 /tmp/setup.log; exit 2; }; } &&
    grep -h 'SN_GCC=' review/deps/*/env.sh &&
    sh review/harness/bin/sn-matrix review/findings/L11-F4-03/run.sh"

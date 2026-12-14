#!/bin/sh
# Validator helper: build and run one TU for ARMv7 in the local image (no network, read-only mounts).
#   arm32.sh <g++|clang++> "<flags>" <src.cpp>
# Run from the repo root. Prints the program output, then "exit=<status of the build or program>".
cxx=$1; flags=$2; src=$3
img=${SN_ARM32_IMAGE:-clion/alpine-arm32/cpp-env:1.0}
. ./review/deps/darwin-arm64/env.sh
root=$(pwd -P)
docker run --rm --pull=never --network none \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" "$img" \
    sh -c "echo \"[\$(uname -m), \$($cxx --version | head -n 1), $flags]\"; $cxx -std=c++20 $flags -ffp-contract=off -w -I include -I '$BOOST_ROOT' '$src' -o /tmp/out && /tmp/out; echo exit=\$?" 2>&1 \
    | grep -v "^WARNING: The requested image's platform"

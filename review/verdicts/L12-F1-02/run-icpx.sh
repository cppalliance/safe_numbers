#!/bin/sh
# Builds and runs min.cpp with a real Intel compiler (icpx) from the local intel/oneapi image.
# Run from the safe_numbers repo root. No network: the image must already be present.
#   review/verdicts/L12-F1-02/run-icpx.sh [icpx flags...]     (default: -O0 -ffp-model=precise)
# Exit 0: contract holds; 1: violated; 2: build or setup problem.
[ -f include/boost/safe_numbers.hpp ] || { echo "run from the safe_numbers repo root" >&2; exit 2; }
[ $# -ge 1 ] || set -- -O0 -ffp-model=precise
boost_root=$(cd ../.. && pwd)
docker image inspect intel/oneapi:latest >/dev/null 2>&1 || { echo "no local intel/oneapi image" >&2; exit 2; }
docker run --rm --network none -v "$boost_root":/boost:ro -w /boost/libs/safe_numbers intel/oneapi:latest \
    bash -lc 'icpx -std=c++20 "$@" -ffp-contract=off -w -I include -I /boost review/verdicts/L12-F1-02/min.cpp -o /tmp/min || exit 2; /tmp/min' icpx "$@"

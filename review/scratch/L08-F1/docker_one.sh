#!/bin/bash
# usage: docker_one.sh <src.cpp> [g++ flags...]   (std::simd backend: -std=c++26 -Wno-template-body are added)
# Builds and runs one TU in the local image gcc:16 (linux/amd64), no network, tree read-only. Run from the repo root.
src=$1; shift
R=$(cd ../.. && pwd -P)
docker run --rm --pull=never --network none --platform linux/amd64 -v "$R":"$R":ro -w "$R/libs/safe_numbers" gcc:16 \
    sh -c "g++ -std=c++26 -w -Wno-template-body -ffp-contract=off -I include -I review/harness -I $R $src -o /tmp/t $* > /tmp/build.log 2>&1 || { grep -m 8 -E 'error|static assertion' /tmp/build.log; echo BUILD-ERROR; exit 3; }; /tmp/t"

#!/bin/sh
# Builds and runs the L08-F1-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
#
# Step 1 (every config): build and run repro.cpp on the host through sn-cxx. Every harness
#   config of an arm64 host selects the array backend (ENV.md), so this step is the control.
# Step 2 (gcc-O0 and gcc-O2 only): build the same TU for the std::simd backend. The docs select
#   that backend for GCC 16 libstdc++ with -std=c++26 on x86 (harness config gcc16-cxx26, which
#   is n/a on an arm64 host and therefore never run by sn-matrix). The step uses the local
#   Docker image gcc:16 (linux/amd64, GCC 16.2.0) with -std=c++26 and the optimization flags
#   of the config; no network, the Boost tree is mounted read-only, outputs stay in the container.
#   A build that fails on the 'raw_lanes' diagnostic is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L08-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro" || exit 1

case "$cfg" in
    gcc-O0) opt="-O0 -g" ;;
    gcc-O2) opt="-O2" ;;
    *) exit 0 ;;
esac

host="$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)"
[ -f "review/deps/$host/env.sh" ] || { echo "setup: harness not set up on $host"; exit 2; }
. "./review/deps/$host/env.sh"
root=$(pwd -P)
command -v docker > /dev/null 2>&1 || { echo "setup: docker not found (needed to reach an x86 GCC 16 for the std::simd backend)"; exit 2; }
docker image inspect gcc:16 > /dev/null 2>&1 || { echo "setup: local Docker image gcc:16 not found"; exit 2; }

docker run --rm --pull=never --network none --platform linux/amd64 \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" gcc:16 \
    sh -c "uname -m; g++ --version | head -n 1; g++ -std=c++26 $opt -ffp-contract=off -w -I include -I '$BOOST_ROOT' '$dir/repro.cpp' -o /tmp/repro && /tmp/repro" \
    > "$out/std.log" 2>&1
rc=$?
cat "$out/std.log"

if grep -q "error:" "$out/std.log"; then
    if grep -q "'raw_lanes' was not declared in this scope" "$out/std.log"; then
        echo "VIOLATION: boost/safe_numbers/simd.hpp does not compile with GCC 16 -std=c++26 on x86-64 (std::simd backend): 'raw_lanes' was not declared in this scope (detail/simd/signed_ops.hpp:78)"
        exit 1
    fi
    exit 2
fi

if [ $rc -eq 0 ] && grep -q "^backend: std::simd" "$out/std.log"; then
    exit 0
fi
if grep -q "VIOLATION" "$out/std.log"; then
    exit 1
fi
exit 2

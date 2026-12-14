#!/bin/sh
# Builds and runs the L12-F2-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
#
# Step 1 (every config): build and run repro.cpp on the host through sn-cxx. On an arm64 or
#   x86-64 host this is the control: the vector unit follows IEEE 754 for subnormals there.
# Step 2 (gcc-O0, gcc-O2, clang-O0, clang-O2 only): build the same TU for 32-bit ARM (ARMv7,
#   hard float), a target no harness config of this host provides. The step uses the local
#   Docker image clion/alpine-arm32/cpp-env:1.0 (armv7l, GCC 14.2, Clang 19.1; run under
#   emulation) with the compiler family and the optimization level of the config and the
#   compiler's default FPU; no network, the Boost tree is mounted read-only, outputs stay in
#   the container.
#   Set SN_ARM32_IMAGE to use another ARMv7 image; set SN_SKIP_ARM32=1 to run step 1 only.
#   SN_REPRO_FLAGS adds compiler flags to step 2 (the controls of claim.md, for example
#   -mfpu=vfpv3-d16, -fno-slp-vectorize or -DSN_BARE_ONLY).
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L12-F2-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro"
rc=$?
[ $rc -eq 0 ] || exit $rc

case "$cfg" in
    gcc-O0) cxx=g++; opt="-O0 -g" ;;
    gcc-O2) cxx=g++; opt="-O2" ;;
    clang-O0) cxx=clang++; opt="-O0 -g" ;;
    clang-O2) cxx=clang++; opt="-O2" ;;
    *) exit 0 ;;
esac
[ -z "${SN_SKIP_ARM32:-}" ] || exit 0

img=${SN_ARM32_IMAGE:-clion/alpine-arm32/cpp-env:1.0}
host="$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)"
[ -f "review/deps/$host/env.sh" ] || { echo "setup: harness not set up on $host"; exit 2; }
. "./review/deps/$host/env.sh"
root=$(pwd -P)
command -v docker > /dev/null 2>&1 || { echo "setup: docker not found (needed to reach a 32-bit ARM target)"; exit 2; }
docker image inspect "$img" > /dev/null 2>&1 || { echo "setup: local Docker image $img not found"; exit 2; }

flags="-std=c++20 $opt -ffp-contract=off -w ${SN_REPRO_FLAGS:-}"
docker run --rm --pull=never --network none \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" "$img" \
    sh -c "echo \"arm32 step: \$(uname -m), \$($cxx --version | head -n 1), flags: $flags\"; $cxx $flags -I include -I '$BOOST_ROOT' '$dir/repro.cpp' -o /tmp/repro && /tmp/repro" \
    > "$out/arm32.log" 2>&1
rc=$?
grep -v "^WARNING: The requested image's platform" "$out/arm32.log"

if grep -q "^VIOLATION" "$out/arm32.log"; then
    exit 1
fi
if [ $rc -eq 0 ] && grep -q -E "^(ok: |BARE: )" "$out/arm32.log"; then
    exit 0
fi
exit 2

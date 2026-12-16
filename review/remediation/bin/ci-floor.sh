#!/bin/sh
# ci-floor.sh: run a library's full Jamfile suite on the CI floor at -O3 (plan section 6).
# usage: ci-floor.sh LIB_ROOT STEM_PREFIX [--baseline]
#   LIB_ROOT     library root (worktree) to test
#   STEM_PREFIX  result file prefix, e.g. charconv-e869922 or charconv-all
#   --baseline   also copy each result file into RD/baseline/
# Configurations: g++ 9.4 (ubuntu-x64-2004, cxx11 and gnu2a with
# -Wno-error=maybe-uninitialized), g++ 13.3 (ubuntu-arm64, cxx11 and cxx20),
# g++ 14.2 (alpine-i386, cxx11 and cxx20), host g++-16 and Apple clang (cxx11, cxx20).
# The three containers run in parallel; the host runs after them.
# Results: WT/_runs/<STEM_PREFIX>-<toolchain>-<std>-O3.txt
set -u
LIB=$1
PREFIX=$2
COPY=${3:-}
BOOST=/Users/mattborland/Documents/boost
WT=/Users/mattborland/Documents/sn-remediation
RD=$BOOST/libs/safe_numbers/review/remediation

save()
{
    stem=$1
    if [ "$COPY" = "--baseline" ]; then
        cp "$WT/_runs/$stem.txt" "$RD/baseline/$stem.txt"
    fi
    echo "$stem: $(grep '^jam-suite: pass' "$WT/_runs/$stem.stdout")"
}

docker_run()
{
    image=$1; tc=$2; std=$3; dialect=$4; shift 4
    stem=$PREFIX-$tc-$dialect$std-O3
    case $dialect in cxx) d=iso;; gnu) d=gnu;; esac
    "$RD/bin/jam-docker.sh" "$image" --lib-root "$LIB" --boost "$BOOST" \
        --toolset gcc --cxx g++ --std "$std" --dialect "$d" --opt -O3 --jobs 5 \
        --timeout 1800 --compile-timeout 3600 --out "$WT/_runs/$stem.txt" \
        --log-dir "$WT/_runs/$stem" "$@" > "$WT/_runs/$stem.stdout" 2>&1
    save "$stem"
}

host_run()
{
    tc=$1; cxx=$2; ts=$3; std=$4
    stem=$PREFIX-$tc-cxx$std-O3
    "$RD/bin/jam-suite.sh" --lib-root "$LIB" --boost "$BOOST" --cxx "$cxx" --toolset "$ts" \
        --std "$std" --opt -O3 --jobs 8 --out "$WT/_runs/$stem.txt" \
        --log-dir "$WT/_runs/$stem" > "$WT/_runs/$stem.stdout" 2>&1
    save "$stem"
}

(
    docker_run clion/ubuntu-x64-2004/cpp-env:1.0 gcc9 11 cxx
    docker_run clion/ubuntu-x64-2004/cpp-env:1.0 gcc9 2a gnu --extra-flags -Wno-error=maybe-uninitialized
) &
(
    docker_run clion/ubuntu-arm64/cpp-env:1.0 gcc13arm64 11 cxx
    docker_run clion/ubuntu-arm64/cpp-env:1.0 gcc13arm64 20 cxx
) &
(
    docker_run clion/alpine-i386/cpp-env:1.0 gcc14i386 11 cxx
    docker_run clion/alpine-i386/cpp-env:1.0 gcc14i386 20 cxx
) &
wait
for std in 11 20; do
    host_run gcc16 /opt/homebrew/bin/g++-16 gcc "$std"
    host_run appleclang21 /usr/bin/clang++ clang "$std"
done

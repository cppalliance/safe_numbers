#!/bin/sh
# ci-floor.sh: run a library's full Jamfile suite on the CI floor at -O3 (plan section 6).
# usage: ci-floor.sh LIB_ROOT STEM_PREFIX [--baseline]
#   LIB_ROOT     library root (worktree) to test
#   STEM_PREFIX  result file prefix, e.g. charconv-e869922 or charconv-all
#   --baseline   also copy each result file into RD/baseline/
# Environment (defaults reproduce the Charconv configuration):
#   CI_STDS      standards for every toolchain, default "11 20" (g++ 9.4 spells 20 as 2a)
#   CI_GCC9_GNU  1 (default): g++ 9.4 runs the first standard in iso mode and gnu2a with
#                -Wno-error=maybe-uninitialized; 0: g++ 9.4 runs every CI_STDS entry in iso mode
#   CI_TESTLIB   directory holding <toolchain>/libboost_unit_test_framework.a (toolchains gcc9,
#                gcc13arm64, gcc14i386, gcc16, appleclang21); unset: no Boost.Test
#   CI_TIMEOUT   per-entry run timeout in seconds, default 1800
# Configurations: g++ 9.4 (ubuntu-x64-2004), g++ 13.3 (ubuntu-arm64), g++ 14.2 (alpine-i386),
# host g++-16 and Apple clang. The three containers run in parallel; the host runs after them.
# Results: WT/_runs/<STEM_PREFIX>-<toolchain>-<dialect><std>-O3.txt
set -u
LIB=$1
PREFIX=$2
COPY=${3:-}
STDS=${CI_STDS:-11 20}
GCC9_GNU=${CI_GCC9_GNU:-1}
TESTLIB=${CI_TESTLIB:-}
TIMEOUT=${CI_TIMEOUT:-1800}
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

testlib_opt()
{
    if [ -n "$TESTLIB" ]; then
        echo "--test-lib $TESTLIB/$1/libboost_unit_test_framework.a"
    fi
}

docker_run()
{
    image=$1; tc=$2; std=$3; dialect=$4; shift 4
    stem=$PREFIX-$tc-$dialect$std-O3
    case $dialect in cxx) d=iso;; gnu) d=gnu;; esac
    # shellcheck disable=SC2046
    "$RD/bin/jam-docker.sh" "$image" --lib-root "$LIB" --boost "$BOOST" \
        --toolset gcc --cxx g++ --std "$std" --dialect "$d" --opt -O3 --jobs 5 \
        --timeout "$TIMEOUT" --compile-timeout 3600 --out "$WT/_runs/$stem.txt" \
        --log-dir "$WT/_runs/$stem" $(testlib_opt "$tc") "$@" > "$WT/_runs/$stem.stdout" 2>&1
    save "$stem"
}

host_run()
{
    tc=$1; cxx=$2; ts=$3; std=$4
    stem=$PREFIX-$tc-cxx$std-O3
    # shellcheck disable=SC2046
    "$RD/bin/jam-suite.sh" --lib-root "$LIB" --boost "$BOOST" --cxx "$cxx" --toolset "$ts" \
        --std "$std" --opt -O3 --jobs 8 --timeout "$TIMEOUT" --out "$WT/_runs/$stem.txt" \
        --log-dir "$WT/_runs/$stem" $(testlib_opt "$tc") > "$WT/_runs/$stem.stdout" 2>&1
    save "$stem"
}

gcc9_std()
{
    if [ "$1" = 20 ]; then echo 2a; else echo "$1"; fi
}

(
    if [ "$GCC9_GNU" = 1 ]; then
        first=${STDS%% *}
        docker_run clion/ubuntu-x64-2004/cpp-env:1.0 gcc9 "$(gcc9_std "$first")" cxx
        docker_run clion/ubuntu-x64-2004/cpp-env:1.0 gcc9 2a gnu --extra-flags -Wno-error=maybe-uninitialized
    else
        for std in $STDS; do
            docker_run clion/ubuntu-x64-2004/cpp-env:1.0 gcc9 "$(gcc9_std "$std")" cxx
        done
    fi
) &
(
    for std in $STDS; do
        docker_run clion/ubuntu-arm64/cpp-env:1.0 gcc13arm64 "$std" cxx
    done
) &
(
    for std in $STDS; do
        docker_run clion/alpine-i386/cpp-env:1.0 gcc14i386 "$std" cxx
    done
) &
wait
for std in $STDS; do
    host_run gcc16 /opt/homebrew/bin/g++-16 gcc "$std"
    host_run appleclang21 /usr/bin/clang++ clang "$std"
done

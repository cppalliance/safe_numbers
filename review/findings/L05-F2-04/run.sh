#!/bin/sh
# Builds and runs the L05-F2-04 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Each of four valid calls is built three ways:
#   a) without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, with -fsanitize=address   (control)
#   b) with the macro, without AddressSanitizer added                                (control)
#   c) with the macro and -fsanitize=address
# a) and b) must build and return 0, otherwise exit 2. c) must build and return 0 as well: the
# calls are valid, so a build stopped by the compile-time check is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L05-F2-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
asan=-fsanitize=address
# a config that is already an AddressSanitizer build needs no extra flag for control b)
case "$cfg" in clang-asan|clang-fuzz) plain_note="(config has ASan built in)" ;; *) plain_note="" ;; esac

rc=0
for n in 1 2 3 4; do
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/a$n" -DSN_CASE=$n -UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT $asan > "$out/a$n.log" 2>&1 || { cat "$out/a$n.log"; exit 2; }
    "$out/a$n" > "$out/a$n.out" 2>&1 || { echo "control a (macro off, ASan) failed:"; cat "$out/a$n.out"; exit 2; }
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/b$n" -DSN_CASE=$n $ca > "$out/b$n.log" 2>&1 || { echo "control b (macro on, no ASan added) does not build $plain_note:"; head -n 20 "$out/b$n.log"; exit 2; }
    "$out/b$n" > "$out/b$n.out" 2>&1 || { echo "control b (macro on, no ASan added) failed:"; cat "$out/b$n.out"; exit 2; }
    what=$(sed 's/^ok: //' "$out/b$n.out" | head -n 1)
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/c$n" -DSN_CASE=$n $ca $asan > "$out/c$n.log" 2>&1; then
        "$out/c$n" > "$out/c$n.out" 2>&1 || { cat "$out/c$n.out"; rc=1; }
    elif grep -q '_compile_assert_fail' "$out/c$n.log"; then
        msg=$(grep -o 'declared with attribute error: .*' "$out/c$n.log" | head -n 1)
        [ -n "$msg" ] || msg="link error: undefined $(grep -o '_compile_assert_fail_[0-9]*' "$out/c$n.log" | head -n 1)"
        echo "VIOLATION: valid call does not build with the macro and -fsanitize=address: $what ($msg)"
        rc=1
    else
        cat "$out/c$n.log"
        exit 2
    fi
done
exit $rc

#!/bin/sh
# Builds and runs the L11-F4-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
#
# The macro is defined here in every config. Per operator (the first three examples of the page):
#   control: one constant violation in a try block in main, at the level of the config, must be
#            rejected through _compile_assert_fail. If it is not (an -O0 config, where the checks
#            are inert), the operator is skipped.
#   A:       five such violations in main, at the level of the config;
#   B:       the one violation next to one runtime use of the operator, with -Os appended;
#   C:       the one violation alone, with -Og appended.
# A, B and C must be rejected too. One that builds is run and prints the VIOLATION line, which
# starts with the part in brackets. SN_PARTS selects the parts (default "A B C"); part A alone is
# the case at the optimization levels the page names: SN_PARTS=A run.sh gcc-O2
# Clang configs are not compared (the page hedges Clang; GCC is its reference toolset): exit 0.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
case "$cfg" in
    clang-*) echo "$cfg: Clang is not compared by this reproducer (GCC is the reference toolset of the page)"; exit 0 ;;
esac
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L11-F4-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
macro=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT

# build <tag> <flags...>: 0 builds, 1 rejected by a check, 2 other failure
build() {
    tag=$1; shift
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/$tag" $macro "$@" >"$out/$tag.log" 2>&1; then
        return 0
    fi
    grep -q '_compile_assert_fail' "$out/$tag.log" && return 1
    cat "$out/$tag.log"
    return 2
}

# expect_rejected <tag> <what> <flags...>
expect_rejected() {
    tag=$1; what=$2; shift 2
    build "$tag" "$@"
    rc=$?
    [ $rc -eq 2 ] && exit 2
    if [ $rc -eq 0 ]; then
        "$out/$tag"
        [ $? -eq 1 ] && status=1
    else
        echo "$what: rejected"
    fi
}

status=0
for op in 1 2 3; do
    build "c$op" -DSN_OP=$op -DSN_LINES=1
    rc=$?
    [ $rc -eq 2 ] && exit 2
    if [ $rc -eq 0 ]; then
        echo "operator $op: one violation in main is not rejected in $cfg (checks not active here), skipped"
        continue
    fi
    echo "operator $op: one violation in main is rejected in $cfg (control)"
    for part in ${SN_PARTS:-A B C}; do
        case "$part" in
            A) expect_rejected "a$op" "[A] operator $op, five violations in main" -DSN_OP=$op -DSN_LINES=5 '-DSN_LEVEL="[A] the level of the config"' ;;
            B) expect_rejected "b$op" "[B] operator $op, -Os, next to another use" -DSN_OP=$op -DSN_LINES=1 -DSN_OTHER_USE -Os '-DSN_LEVEL="[B] -Os"' ;;
            C) expect_rejected "g$op" "[C] operator $op, -Og" -DSN_OP=$op -DSN_LINES=1 -Og '-DSN_LEVEL="[C] -Og"' ;;
        esac
    done
done
exit $status

#!/bin/sh
# Builds and runs the L10-F4-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
# "Rejects valid code": `x op= y` must be accepted wherever `x op y` is, with y an operand that
# converts implicitly to the type of x (C.API.REFWRAP.1, C.UINT.COMPOUND.1, C.SINT.COMPOUND.1).
# Step 1: positive control (-DSN_FORM=0) must build and return 0: the binary operators, the bitwise
#         compound assignments and the bounded compound assignments accept the same operands.
# Step 2: one build per form (-DSN_FORM=1..10). A build rejected with "no match for operator" is the
#         violation. A form that builds must return 0 (`x op= y` equals `x op y`).
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L10-F4-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -DSN_FORM=0 > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2

# GCC: "no match for 'operator+='"; Clang: "no viable overloaded '+='"
pattern="no match for .operator[-+*/%]=|no viable overloaded .[-+*/%]="

describe() {
    case "$1" in
        1) echo "u32 += std::reference_wrapper<u32>" ;;
        2) echo "u32 -= std::reference_wrapper<const u32>" ;;
        3) echo "u32 *= std::reference_wrapper<u32>" ;;
        4) echo "u32 /= std::reference_wrapper<u32>" ;;
        5) echo "u32 %= std::reference_wrapper<u32>" ;;
        6) echo "u32 += std::atomic<u32>" ;;
        7) echo "u32 *= a class with operator u32()" ;;
        8) echo "i64 %= std::reference_wrapper<i64>" ;;
        9) echo "sat_u8 += std::reference_wrapper<sat_u8>" ;;
        10) echo "u128 -= std::reference_wrapper<u128>" ;;
    esac
}

rc=0
form=1
while [ "$form" -le 10 ]; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$form" -DSN_FORM=$form > "$out/log$form" 2>&1; then
        "$out/probe$form"
        case $? in
            0) ;;
            *) echo "VIOLATION: form $form ($(describe $form)) builds but differs from the binary operator"; rc=1 ;;
        esac
    elif grep -E -q "$pattern" "$out/log$form"; then
        echo "VIOLATION: form $form ($(describe $form)) does not compile, although the binary operator accepts the same operand"
        rc=1
    else
        cat "$out/log$form"
        exit 2
    fi
    form=$((form + 1))
done
exit $rc

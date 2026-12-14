#!/bin/sh
# Builds and runs the L03-F4-04 reproducer in config $1 (default gcc-O2), with -std=c++23 added
# after the source (SN_STD overrides it, for example SN_STD=-std=c++26). Run from the repo root.
# "Rejects valid code": every static constant of std::numeric_limits<basis_type> must exist in
# the specialization of the safe type (C.LIMITS.INT.1, C.LIMITS.FLOAT.1, C.LIMITS.BOUNDED.1).
# Step 1: the control build (the members of the builtin types under C++23) must build and pass.
# Step 2: one build per member use on a safe type (-DSN_FORM=1..5). A build that fails because the
#         member does not exist is the violation. A build that succeeds is run and compares the
#         value with the basis type.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
std=${SN_STD:--std=c++23}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L03-F4-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" "$std" > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2
rc=0
for form in 1 2 3 4 5; do
    case $form in
        1) name="std::numeric_limits<u8>::has_denorm" ;;
        2) name="std::numeric_limits<i32>::has_denorm_loss" ;;
        3) name="std::numeric_limits<f64>::has_denorm" ;;
        4) name="std::numeric_limits<sat_u128>::has_denorm" ;;
        *) name="std::numeric_limits<bounded_uint<0U, 100U>>::has_denorm" ;;
    esac
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$form" "$std" -DSN_FORM=$form > "$out/log$form" 2>&1; then
        "$out/probe$form"
        case $? in
            0) ;;
            1) rc=1 ;;
            *) exit 2 ;;
        esac
    elif grep -E -q "(is not a member of|no member named) '?has_denorm|'has_denorm(_loss)?' is not a member of|no member named 'has_denorm(_loss)?' in" "$out/log$form"; then
        echo "VIOLATION: $name does not compile with $std: the member does not exist (it exists for the basis type)"
        rc=1
    else
        cat "$out/log$form"
        exit 2
    fi
done
exit $rc

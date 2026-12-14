#!/bin/sh
# Builds and runs the L10-F4-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# "Accepts ill-formed code": the bounds of bounded_int are signed integers (C.BOUNDED.BOUNDTYPES.1,
# bounded_int.adoc:14), so a declaration with floating-point bounds must not compile.
# Step 1: positive control (-DSN_FORM=0, integer bounds) must build and return 0.
# Step 2: negative controls (-DSN_FORM=100 bool bounds, 101 bounded_uint<0.0, 1.0>) must be
#         rejected with a constraint error.
# Step 3: one build per form (-DSN_FORM=1..6). A build that succeeds is the violation; the program
#         then prints what the type did. A build rejected with a constraint error holds.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L10-F4-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -DSN_FORM=0 > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2

# A rejected bound: GCC says "template constraint failure", Clang says "constraints not satisfied".
# A static_assert on the bound type counts too.
pattern="template constraint failure|constraints not satisfied|static assertion failed|static_assert failed"

for neg in 100 101; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/neg$neg" -DSN_FORM=$neg > "$out/log$neg" 2>&1; then
        echo "setup problem: negative control $neg compiled"
        exit 2
    fi
    if ! grep -E -q "$pattern" "$out/log$neg"; then
        cat "$out/log$neg"
        exit 2
    fi
done

rc=0
form=1
while [ "$form" -le 6 ]; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$form" -DSN_FORM=$form > "$out/log$form" 2>&1; then
        "$out/probe$form"
        case $? in
            1) rc=1 ;;
            *) echo "setup problem: form $form built but did not report"; exit 2 ;;
        esac
    elif grep -E -q "$pattern" "$out/log$form"; then
        : # rejected with a constraint error: the contract holds for this form
    else
        cat "$out/log$form"
        exit 2
    fi
    form=$((form + 1))
done
exit $rc

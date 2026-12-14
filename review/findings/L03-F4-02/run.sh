#!/bin/sh
# Builds and runs the L03-F4-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
# "Accepts ill-formed code": a safe integer must not convert to bool (also contextually), to a
# character type or to a floating-point type (C.CONV.TARGETS.1, C.API.IMPLICIT.1).
# Step 1: positive control (-DSN_FORM=0, the comparison form) must build and return 0.
# Step 2: negative control (-DSN_FORM=100, `if (i32)`) must be rejected with a conversion-to-bool error.
# Step 3: one build per use (-DSN_FORM=1..19). A build that succeeds is the violation; the program
#         then prints what the conversion did. A build rejected for a conversion error holds.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L03-F4-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -DSN_FORM=0 > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2

# A rejected conversion: GCC says "could not convert" or "invalid 'static_cast'" or "cannot convert",
# Clang says "is not contextually convertible to 'bool'", "no viable conversion", "cannot convert"
# or "no matching conversion". A deleted conversion function or a static_assert in it counts too.
pattern="could not convert|cannot convert|invalid .?static_cast|not contextually convertible|no viable conversion|no matching conversion|no match for .operator|invalid argument type|invalid operands|deleted function|static assertion failed|static_assert failed"

if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/neg" -DSN_FORM=100 > "$out/log100" 2>&1; then
    echo "setup problem: the negative control (if (i32)) compiled"
    exit 2
fi
if ! grep -E -q "$pattern" "$out/log100"; then
    cat "$out/log100"
    exit 2
fi

rc=0
form=1
while [ "$form" -le 19 ]; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$form" -DSN_FORM=$form > "$out/log$form" 2>&1; then
        "$out/probe$form"
        case $? in
            1) rc=1 ;;
            *) echo "setup problem: form $form built but did not report"; exit 2 ;;
        esac
    elif grep -E -q "$pattern" "$out/log$form"; then
        : # rejected for a conversion error: the contract holds for this form
    else
        cat "$out/log$form"
        exit 2
    fi
    form=$((form + 1))
done
exit $rc

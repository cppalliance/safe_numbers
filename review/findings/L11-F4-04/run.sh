#!/bin/sh
# Checks the L11-F4-04 claim in config $1 (default clang-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
#
# The macro is defined here in every config. Each shape of repro.cpp holds one constant zero
# divisor on a line marked HERE. The build must stop through _compile_assert_fail; when it does
# not (an -O0 config, or a sanitizer build that drops the check) the shape is skipped.
# The page promises the report "at the exact call site, with a message describing the violated
# precondition" (compile_time_checks.adoc:77). So the output of the failed build must name the
# marked line of repro.cpp and must contain the text "division by zero".
cfg=${1:-clang-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L11-F4-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
src="$dir/repro.cpp"
status=0
for shape in 1 2; do
    # line of the marked statement of this shape: the first HERE for shape 1, the second for shape 2
    line=$(grep -n '// HERE' "$src" | sed -n "${shape}p" | cut -d: -f1)
    [ -n "$line" ] || { echo "marker not found"; exit 2; }
    if review/harness/bin/sn-cxx "$cfg" "$src" -o "$out/repro$shape" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_SHAPE=$shape >"$out/log$shape.txt" 2>&1; then
        echo "shape $shape: not rejected in $cfg, nothing to check"
        continue
    fi
    if ! grep -q '_compile_assert_fail' "$out/log$shape.txt"; then
        echo "shape $shape failed to build for another reason:"; cat "$out/log$shape.txt"; exit 2
    fi
    # "In file included from repro.cpp:N" lines are the include chain, not a location of the violation
    if grep -v 'In file included from' "$out/log$shape.txt" | grep -q "repro\.cpp:$line[:,]"; then
        where="names repro.cpp:$line"
    else
        where=""
    fi
    if grep -q 'division by zero' "$out/log$shape.txt"; then
        what="names the condition"
    else
        what=""
    fi
    if [ -n "$where" ] && [ -n "$what" ]; then
        echo "shape $shape: the diagnostic $where and $what"
        continue
    fi
    first=$(grep -m 1 -E 'error:|Undefined symbols|undefined reference|undefined symbol' "$out/log$shape.txt" | cut -c1-200)
    [ -n "$where" ] || where="does not name repro.cpp:$line"
    [ -n "$what" ] || what="does not contain the text \"division by zero\""
    echo "VIOLATION: shape $shape (zero divisor on repro.cpp:$line) is rejected, but the output $where and $what. First error line: $first"
    status=1
done
exit $status

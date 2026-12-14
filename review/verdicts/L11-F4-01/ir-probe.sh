#!/bin/sh
# Shows which compile-assert error calls the Clang front end emits for min.cpp form 1, before
# any LLVM pass runs. Run from the repo root. $1 is the clang++ to use (default /usr/bin/clang++).
cxx=${1:-/usr/bin/clang++}
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L11-F4-01-ir.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
flags="-std=c++20 -O2 -ffp-contract=off -w -I include -I ${BOOST_ROOT:-../..} -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"

"$cxx" --version | head -n 1
# shellcheck disable=SC2086
"$cxx" $flags -DMIN_FORM=1 -S -emit-llvm -Xclang -disable-llvm-passes "$(dirname "$0")/min.cpp" -o "$out/f1.ll" || exit 2

echo "error-attribute messages reachable in the unoptimized module:"
grep -o '"dontcall-error"="[^"]*"' "$out/f1.ll" | sort | uniq -c
echo "calls to llvm.is.constant in the unoptimized module: $(grep -c 'call.*@llvm.is.constant' "$out/f1.ll")"
echo "signed_div_helper<throw_exception, int>::apply body, lines that mention the checks:"
awk '/^define.*signed_div_helper.*apply/ { on = 1 } on && /is.constant|compile_assert_fail/ { print "  " $0 } on && /^}/ { on = 0 }' "$out/f1.ll" | cut -c1-200

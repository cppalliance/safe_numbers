#!/bin/sh
# Builds min.cpp in config $1 (default clang-O2). Run from the repo root.
# Exit 0: constant evaluation accepted and runtime correct. Exit 1: the static assertions do not
# build while the runtime-only build is correct, or the runtime output is wrong. Exit 2: setup problem.
cfg=${1:-clang-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L01-F1-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/full" > "$out/full.log" 2>&1; then
    echo "$cfg: full build ok (every static_assert accepted)"
    "$out/full"
    exit $?
fi

grep -q '^sn-cxx: unavailable:' "$out/full.log" && { cat "$out/full.log"; exit 2; }
echo "$cfg: full build FAILED:"
grep -E 'error:|note: cannot' "$out/full.log" | sed 's/^/    /'

review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/rt" -DMIN_RUNTIME_ONLY > "$out/rt.log" 2>&1 || { cat "$out/rt.log"; exit 2; }
echo "$cfg: runtime-only build ok"
"$out/rt" || exit 1
echo "VIOLATION: $cfg rejects constexpr to_chars in base 2 for values that use every bit; the runtime call is correct"
exit 1

#!/bin/sh
# Fuzz one target. Run from the repo root:
#
#   sh review/harness/fuzz/run.sh <target> <seconds> [config]
#
# target: fuzz_int_ops | fuzz_conversions | fuzz_charconv | fuzz_float_ops (the fuzz_ prefix is optional)
# config: clang-fuzz (libFuzzer, the default when available) or any sn-cxx config (seeded random
#         driver biased to edge values; seed from SN_FUZZ_SEED, default 20261211).
# Work dir: a fresh temp dir per run (kept, path printed), so concurrent runs never share a
# binary; set SN_FUZZ_DIR to reuse $SN_FUZZ_DIR/<target>.<config> (corpus/, artifacts/) across runs.
# SN_FUZZ_SKIP="C.X.Y.1,..." disables the checks of known findings.
# Exit 0: no violation; 1: a violation ("VIOLATION:" line or a sanitizer report); 2: build or setup
# problem; 3: the fuzzer failed in another way (see the work dir).

set -u
[ -f include/boost/safe_numbers.hpp ] || { echo "fuzz: run from the safe_numbers repo root" >&2; exit 2; }
[ $# -ge 2 ] || { echo "usage: fuzz/run.sh <target> <seconds> [config]" >&2; exit 2; }
target=$1; secs=$2; cfg=${3:-}
case "$target" in fuzz_*) ;; *) target="fuzz_$target" ;; esac
src="review/harness/fuzz/$target.cpp"
[ -f "$src" ] || { echo "fuzz: no target $src" >&2; exit 2; }
host="$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)"
if [ -z "$cfg" ]; then
    if grep -q '^clang-fuzz ok' "review/deps/$host/configs.txt" 2>/dev/null; then cfg=clang-fuzz; else cfg=gcc-O2; fi
fi
if [ -n "${SN_FUZZ_DIR:-}" ]; then
    work="$SN_FUZZ_DIR/$target.$cfg"
else
    work=$(mktemp -d "${TMPDIR:-/tmp}/sn-fuzz.$target.$cfg.XXXXXX") || exit 2
fi
mkdir -p "$work/corpus" "$work/artifacts"
extra=""
[ "$cfg" = clang-fuzz ] && extra="-DSN_LIBFUZZER"
# shellcheck disable=SC2086
review/harness/bin/sn-cxx "$cfg" "$src" -o "$work/bin" $extra || { echo "fuzz: build failed" >&2; exit 2; }
# The fuzzer's output goes to the terminal and to $work/fuzz.log.
if [ "$cfg" = clang-fuzz ]; then
    "$work/bin" -max_total_time="$secs" -artifact_prefix="$work/artifacts/" -print_final_stats=1 "$work/corpus" > "$work/fuzz.log" 2>&1
else
    "$work/bin" "$secs" "${SN_FUZZ_SEED:-20261211}" > "$work/fuzz.log" 2>&1
fi
rc=$?
cat "$work/fuzz.log"
echo "fuzz: $target in $cfg for ${secs}s: exit $rc (work dir $work)"
[ $rc -eq 0 ] && exit 0
grep -q -E '^VIOLATION: |runtime error:|ERROR: AddressSanitizer|ERROR: UndefinedBehaviorSanitizer' "$work/fuzz.log" && exit 1
exit 3

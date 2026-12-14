#!/bin/sh
# Validator build script for min.cpp. Usage: min.sh <config>. Run from the repo root.
# Prints the outcome for: macro off, macro on (lazy binding), macro on (RTLD_NOW).
cfg=${1:-clang-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/snv-L05-F2-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
shared="-shared -fPIC"
dl=""
case "$(uname -s)" in
    Darwin) shared="$shared -undefined dynamic_lookup" ;;
    *) dl="-ldl" ;;
esac
review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/host" $dl || exit 2
review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/off.so" -DSN_PLUGIN $shared || exit 2
printf 'macro off:        '; "$out/host" "$out/off.so"; echo "  host rc=$?"
if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/on.so" -DSN_PLUGIN $shared $ca > "$out/on.log" 2>&1; then
    echo "macro on: shared library BUILT (no diagnostic)"
    echo "  undefined symbols: $(nm -u "$out/on.so" | grep -c compile_assert_fail) x _compile_assert_fail_N"
    printf 'macro on (lazy):  '; "$out/host" "$out/on.so"; echo "  host rc=$?"
    printf 'macro on (now):   '; "$out/host" "$out/on.so" now; echo "  host rc=$?"
else
    echo "macro on: build stopped: $(grep -m1 -E 'error:|Undefined symbols' "$out/on.log" | cut -c1-200)"
fi

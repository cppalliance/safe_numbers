#!/bin/sh
# Builds and runs the L05-F2-03 reproducer in config $1 (default gcc-O2). Run from the repo root.
# The violation shows in the optimized Clang configs (clang-O2, clang-ubsan, clang-asan, clang-fuzz).
# The reproducer is a shared library (repro.cpp with -DSN_PLUGIN) and a host that loads it.
# Step 1 (control): library built without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT; the host must
#         report that both failing operations threw std::domain_error. Otherwise exit 2.
# Step 2: library built with the macro.
#         - the build is stopped by the check (GCC: compile error): the violation is reported at
#           build time, which is the documented outcome for the constant case; exit 0.
#         - the library builds (Clang; the check's failure function stays an undefined symbol of
#           the shared library): the host must behave as in step 1 (C.CA.NOCHANGE.1). A process
#           that ends instead of throwing is the violation.
# Shared libraries may have undefined symbols by default on ELF platforms; on macOS the same
# link mode is -undefined dynamic_lookup (used for bundles and extension modules).
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L05-F2-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
shared="-shared -fPIC"
dl=""
case "$(uname -s)" in
    Darwin) shared="$shared -undefined dynamic_lookup" ;;
    *) dl="-ldl" ;;
esac

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/host" $dl > "$out/host.log" 2>&1 || { cat "$out/host.log"; exit 2; }
# shellcheck disable=SC2086
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/plugin_off.so" -DSN_PLUGIN $shared -UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT > "$out/off.log" 2>&1 || { cat "$out/off.log"; exit 2; }
"$out/host" "$out/plugin_off.so" > "$out/off.out" 2>&1 || { echo "control (macro off) failed:"; cat "$out/off.out"; exit 2; }

# shellcheck disable=SC2086
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/plugin_on.so" -DSN_PLUGIN $shared $ca > "$out/on.log" 2>&1; then
    "$out/host" "$out/plugin_on.so"
    rc=$?
    [ $rc -eq 0 ] || [ $rc -eq 1 ] || exit 2
    exit $rc
elif grep -q '_compile_assert_fail' "$out/on.log"; then
    echo "ok: the build of the shared library is stopped by the check ($(grep -c 'declared with attribute error' "$out/on.log") compile errors)"
    exit 0
else
    cat "$out/on.log"
    exit 2
fi

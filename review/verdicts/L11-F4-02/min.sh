#!/bin/sh
# Builds min.cpp in config $1 (default gcc-O2) with the macro defined. Run from the repo root.
# Extra arguments are passed to the compiler (for example -O3).
# Prints one line for the control (one test) and one for the case (two tests).
# Exit 0: the case is rejected; 1: the case builds while the control is rejected; 2: setup problem.
cfg=${1:-gcc-O2}
[ $# -ge 1 ] && shift
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/snv-L11-F4-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# build <tag> <flags...>: 0 builds, 1 rejected by a check, 2 other failure
build() {
    tag=$1; shift
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/$tag" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT "$@" > "$out/$tag.log" 2>&1; then
        return 0
    fi
    grep -q '_compile_assert_fail' "$out/$tag.log" && return 1
    cat "$out/$tag.log"
    return 2
}

build one -DMIN_ONE "$@"; one=$?
[ $one -eq 2 ] && exit 2
build two "$@"; two=$?
[ $two -eq 2 ] && exit 2

[ $one -eq 1 ] && echo "$cfg $*: control (one test): rejected, $(grep -c 'error: call to' "$out/one.log") compile error(s), $(grep -c 'Undefined symbols\|undefined reference' "$out/one.log") link error(s)"
[ $one -eq 0 ] && echo "$cfg $*: control (one test): builds (checks not active in this config)"
[ $two -eq 1 ] && echo "$cfg $*: case (two tests): rejected, $(grep -c 'error: call to' "$out/two.log") compile error(s), $(grep -c 'Undefined symbols\|undefined reference' "$out/two.log") link error(s)"
if [ $two -eq 0 ]; then
    echo "$cfg $*: case (two tests): builds; $("$out/two")"
    [ $one -eq 1 ] && exit 1
fi
exit 0

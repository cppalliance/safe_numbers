#!/bin/sh
# Validator check for L11-F4-04. Run from the repo root: check.sh <config> [extra compiler flags]
# Builds min.cpp with the macro in the plain and SN_TRY forms and reports, for each rejected
# build, whether the output names the user's line (9 or 17) outside the include chain and
# whether it contains the text "division by zero".
cfg=${1:-clang-O2}
[ $# -ge 1 ] && shift
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L11-F4-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
for form in plain try; do
    if [ "$form" = plain ]; then line=9; def=""; else line=17; def="-DSN_TRY"; fi
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT $def "$@" >"$out/log.txt" 2>&1; then
        echo "$cfg $form: builds (check inactive)"
        continue
    fi
    if grep -q 'error:' "$out/log.txt" && grep -q 'error.*attribute' "$out/log.txt"; then mode="compile-error"; else mode="link-error"; fi
    if grep -v 'In file included from' "$out/log.txt" | grep -q "min\.cpp:$line[:,]"; then site="names min.cpp:$line"; else site="NO min.cpp:$line"; fi
    if grep -q 'division by zero' "$out/log.txt"; then msg="has message"; else msg="NO message"; fi
    users=$(grep -v 'In file included from\|^ *from ' "$out/log.txt" | grep -c 'min\.cpp:[0-9]')
    echo "$cfg $form: rejected ($mode); $site; $msg; lines naming any min.cpp:N outside the include chain: $users"
done

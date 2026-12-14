#!/bin/sh
# Validator's build table for L04-F1-03/min.cpp. Run from the repo root.
#   min.sh <config> <macro: on|off> <TYPE_x or -> <FORM_x or ->
# "-" means the min.cpp default (basic_i32<wrapping_handler>, FORM_RUNTIME_DIV).
# The gcc-ca config defines the macro itself, so its rows are always labelled macro=on(config).
# Prints one line: "<cfg> macro=<m> <type> <form>: <result>" where result is
#   ok                 built, ran, exit 0 (value equals the literal expected value)
#   WRONG-VALUE        built, ran, exit 1
#   TERMINATED(<why>)  built, then died on an uncaught exception or signal
#   BUILD-FAIL(<diag>) did not build; <diag> is the first matching diagnostic
cfg=$1; macro=$2; type=$3; form=$4
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L04-F1-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
flags=""
[ "$form" != "-" ] && flags="$flags -D$form"
[ "$type" != "-" ] && flags="$flags -D$type"
[ "$macro" = "on" ] && flags="$flags -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"
[ "$cfg" = "gcc-ca" ] && macro="on(config)"
# shellcheck disable=SC2086
if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min" $flags > "$out/log" 2>&1; then
    ( "$out/min" > "$out/run" 2>&1 ) 2> /dev/null
    rc=$?
    case $rc in
        0) res="ok" ;;
        1) res="WRONG-VALUE($(head -1 "$out/run"))" ;;
        *) res="TERMINATED(rc=$rc: $(head -1 "$out/run" | cut -c1-120))" ;;
    esac
else
    diag=$(grep -o "declared with attribute error: [a-z0-9 /()%-]*\|declared with 'error' attribute: [a-z0-9 /()%-]*\|call to non-'constexpr' function[^;]*_compile_assert_fail_[0-9]*\|non-constexpr function '_compile_assert_fail_[0-9]*'\|Undefined symbols\|_compile_assert_fail_[0-9]*\|is not a constant expression\|must be initialized by a constant expression" "$out/log" | head -3 | tr '\n' ';')
    [ -n "$diag" ] || diag=$(grep -m 2 'error' "$out/log" | cut -c1-200 | tr '\n' ';')
    res="BUILD-FAIL($diag)"
    [ -n "${MIN_KEEP_LOG:-}" ] && cp "$out/log" "$MIN_KEEP_LOG"
fi
echo "$cfg macro=$macro $type $form: $res"

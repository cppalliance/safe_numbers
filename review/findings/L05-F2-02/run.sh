#!/bin/sh
# Builds the L05-F2-02 reproducer in config $1 (default gcc-O2), always with
# BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT defined. Run from the repo root.
# For each of ten constant operations that fail at runtime it builds the 64-bit form (control)
# and the 128-bit form. The contract requires a build error for both (C.CA.DIAG.1).
#   control builds                     : the check is not active for this operation in this config
#                                        (-O0, or a compiler that misses it); the pair is skipped
#   control diagnosed, 128-bit builds  : VIOLATION (the 128-bit form is not diagnosed)
#   both diagnosed                     : contract holds
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L05-F2-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT

# 20 small builds, four at a time
for n in 1 2 3 4 5 6 7 8 9 10; do
    for w in 0 1; do
        (
            if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/c$n.$w" $ca -DSN_CASE=$n -DSN_WIDE=$w > "$out/c$n.$w.log" 2>&1; then
                echo built > "$out/c$n.$w.res"
            elif grep -q '_compile_assert_fail' "$out/c$n.$w.log"; then
                echo diagnosed > "$out/c$n.$w.res"
            else
                echo other > "$out/c$n.$w.res"
            fi
        ) &
    done
    case $n in 2|4|6|8|10) wait ;; esac
done
wait

rc=0
active=0
for n in 1 2 3 4 5 6 7 8 9 10; do
    case $n in
        1) what="U{10} / U{0}" ;;
        2) what="U{10} % U{0}" ;;
        3) what="S{10} / S{0}" ;;
        4) what="S{10} % S{0}" ;;
        5) what="S{MIN} / S{-1}" ;;
        6) what="S{MIN} % S{-1}" ;;
        7) what="U{MAX} + U{1}" ;;
        8) what="strict_U{10} / strict_U{0}" ;;
        9) what="saturating_div(S{10}, S{0})" ;;
        10) what="overflowing_mod(U{10}, U{0})" ;;
    esac
    c=$(cat "$out/c$n.0.res" 2>/dev/null); t=$(cat "$out/c$n.1.res" 2>/dev/null)
    if [ "$c" = other ] || [ "$t" = other ] || [ -z "$c" ] || [ -z "$t" ]; then
        cat "$out/c$n.0.log" "$out/c$n.1.log"
        exit 2
    fi
    if [ "$c" = built ]; then
        echo "skipped: $what: the 64-bit control is not diagnosed in $cfg"
        continue
    fi
    active=1
    if [ "$t" = built ]; then
        echo "VIOLATION: $what with constant operands: u64/i64 form is a build error, u128/i128 form builds; $("$out/c$n.1" 2>&1 | head -n 1)"
        rc=1
    else
        echo "ok: $what is diagnosed for both widths"
    fi
done
[ $active -eq 1 ] || echo "note: no control is diagnosed in $cfg (the checks are inert without optimization)"
exit $rc

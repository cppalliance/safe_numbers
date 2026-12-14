#!/bin/sh
# Harness selftest (PLAN 6.2 item 9). Run from the repo root:
#
#   sh review/harness/selftest/run.sh
#
# Exits 0 only if every check passes in gcc-O2 and clang-O2 (plus a few single-config checks:
# C++26 probe, gcc-ubsan assumption trap, contraction override, fuzz plants). A build failure, a
# crash, a missing check line or an sn-cxx exit 2 is a failure. Prints "SELFTEST: PASS" or
# "SELFTEST: FAIL".

set -u
[ -f include/boost/safe_numbers.hpp ] || { echo "selftest: run from the safe_numbers repo root" >&2; exit 2; }
tmp=$(mktemp -d "${TMPDIR:-/tmp}/sn-selftest.XXXXXX")
trap 'rm -rf "$tmp"' EXIT INT TERM
fail=0
bin=review/harness/bin
st=review/harness/selftest

note() { printf '%-58s %s\n' "$1" "$2"; [ "$2" = ok ] || fail=1; }

# Builds and runs one selftest TU; requires exit 0, the exact summary line, no FAIL line and
# at least the expected number of "CHECK ...: ok" lines.
run_tu() {
    cfg=$1; name=$2; summary=$3; want=$4
    if ! $bin/sn-cxx "$cfg" "$st/$name.cpp" -o "$tmp/$name.$cfg" > "$tmp/$name.$cfg.build" 2>&1; then
        note "$cfg $name build" "FAIL (see below)"; head -n 20 "$tmp/$name.$cfg.build"; return
    fi
    "$tmp/$name.$cfg" > "$tmp/$name.$cfg.out" 2>&1
    rc=$?
    oks=$(grep -c '^CHECK .*: ok' "$tmp/$name.$cfg.out")
    if [ $rc -eq 0 ] && ! grep -q '^CHECK .*: FAIL' "$tmp/$name.$cfg.out" && \
       [ "$(tail -n 1 "$tmp/$name.$cfg.out")" = "$summary: 0 failure(s)" ] && [ "$oks" -ge "$want" ]; then
        note "$cfg $name ($oks checks)" ok
    else
        note "$cfg $name (rc=$rc, $oks ok of $want)" FAIL
        grep -v ': ok' "$tmp/$name.$cfg.out" | head -n 20
    fi
}

for cfg in gcc-O2 clang-O2; do
    run_tu "$cfg" selftest_int SELFTEST-INT 20
    run_tu "$cfg" selftest_float SELFTEST-FLOAT 10
    run_tu "$cfg" selftest_kit SELFTEST-KIT 1
    # The sweep must report exactly the faults planted by -DSN_SWEEP_PLANT: one per family and op
    # (60 in full u8, 45 in throw u8) and three in strict u8.
    if review/harness/bin/sn-cxx "$cfg" review/harness/exhaustive/sweep.cpp -o "$tmp/sweep.$cfg" -DSN_SWEEP_PLANT > "$tmp/sweep.$cfg.build" 2>&1; then
        for spec in "full 60" "throw 45" "strict 3"; do
            set -- $spec
            line=$("$tmp/sweep.$cfg" "$1" u8 | grep '^SWEEP ')
            case "$line" in
                *", $2 mismatches,"*) note "$cfg sweep $1 u8 reports the $2 planted faults" ok ;;
                *) note "$cfg sweep $1 u8 reports the $2 planted faults" FAIL; echo "  $line" ;;
            esac
        done
    else
        note "$cfg sweep build with SN_SWEEP_PLANT" FAIL; head -n 20 "$tmp/sweep.$cfg.build"
    fi
    # Contraction is off by default in every config, and the witness can see a fused result.
    if $bin/sn-cxx "$cfg" "$st/fma_witness.cpp" -o "$tmp/fma.$cfg" >/dev/null 2>&1 && "$tmp/fma.$cfg" >/dev/null; then
        note "$cfg fp-contract off by default" ok
    else
        note "$cfg fp-contract off by default" FAIL
    fi
done

# The contraction override works where the target has a fused multiply-add (aarch64).
case "$(uname -m)" in
    arm64|aarch64)
        if $bin/sn-cxx gcc-O2 "$st/fma_witness.cpp" -o "$tmp/fmaf" -ffp-contract=fast >/dev/null 2>&1 && ! "$tmp/fmaf" >/dev/null; then
            note "gcc-O2 -ffp-contract=fast after the source fuses" ok
        else
            note "gcc-O2 -ffp-contract=fast after the source fuses" FAIL
        fi ;;
    *) echo "(skipped: -ffp-contract=fast override check needs an FMA target)" ;;
esac

# gcc-ubsan traps BOOST_SAFE_NUMBERS_ASSUME on a forged out-of-domain bounded value (PLAN 2.5).
if $bin/sn-cxx gcc-ubsan "$st/ubsan_assume.cpp" -o "$tmp/ua" >/dev/null 2>&1; then
    # Run through an inner shell so the expected abort is not reported on the terminal.
    sh -c '"$@"; exit $?' sh "$tmp/ua" > "$tmp/ua.out" 2>&1
    if grep -q 'runtime error: execution reached an unreachable program point' "$tmp/ua.out" && ! grep -q '^returned' "$tmp/ua.out"; then
        note "gcc-ubsan traps the bounded domain assumption" ok
    else
        note "gcc-ubsan traps the bounded domain assumption" FAIL; cat "$tmp/ua.out"
    fi
else
    note "gcc-ubsan traps the bounded domain assumption (build)" FAIL
fi

# The int and float fuzz targets report a planted fault (-DSN_FUZZ_PLANT) within seconds.
for t in int_ops float_ops; do
    if $bin/sn-cxx gcc-O2 "review/harness/fuzz/fuzz_$t.cpp" -o "$tmp/fz_$t" -DSN_FUZZ_PLANT >/dev/null 2>&1; then
        sh -c '"$@"; exit $?' sh "$tmp/fz_$t" 20 > "$tmp/fz_$t.out" 2>&1
        rc=$?
        if [ $rc -ne 0 ] && grep -q '^VIOLATION: ' "$tmp/fz_$t.out" && grep -q '^INPUT: ' "$tmp/fz_$t.out"; then
            note "fuzz_$t reports a planted fault" ok
        else
            note "fuzz_$t reports a planted fault (rc=$rc)" FAIL; head -n 3 "$tmp/fz_$t.out"
        fi
    else
        note "fuzz_$t build with SN_FUZZ_PLANT" FAIL
    fi
done

# The probe also holds in C++26, where constexpr exceptions exist (GCC 16).
if $bin/sn-cxx gcc-O2 "$st/selftest_int.cpp" -o "$tmp/int26" -std=c++26 >/dev/null 2>&1 && "$tmp/int26" | grep -q '^CHECK probe-known-answers: ok'; then
    note "gcc-O2 -std=c++26 probe known answers" ok
else
    note "gcc-O2 -std=c++26 probe known answers" FAIL
fi

# The probe's known answers also hold on the third compiler (Clang 23 behind clang-fuzz).
if grep -q '^clang-fuzz ok' "review/deps/$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)/configs.txt"; then
    if $bin/sn-cxx clang-fuzz "$st/probe_only.cpp" -o "$tmp/po" > "$tmp/po.log" 2>&1 && "$tmp/po"; then
        note "clang-fuzz (Clang 23) probe known answers" ok
    else
        note "clang-fuzz (Clang 23) probe known answers" FAIL; head -n 10 "$tmp/po.log"
    fi
fi

# The probe in C++26 on Apple Clang and Clang 23 (compile-time static_asserts).
for cfg in clang-O2 clang-fuzz; do
    if grep -q "^$cfg ok" "review/deps/$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)/configs.txt"; then
        if $bin/sn-cxx "$cfg" "$st/probe_only.cpp" -o "$tmp/po26" -std=c++26 > "$tmp/po26.log" 2>&1 && "$tmp/po26"; then
            note "$cfg -std=c++26 probe known answers" ok
        else
            note "$cfg -std=c++26 probe known answers" FAIL; head -n 10 "$tmp/po26.log"
        fi
    fi
done

# gcc-noexcept: a library throw reaches noexcept_support.cpp and exit_probe reports it.
if grep -q -E '^gcc-noexcept (ok|limited)' "review/deps/$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)/configs.txt"; then
    run_tu gcc-noexcept noexcept_path SELFTEST-NOEXCEPT 1
fi

# sn-cxx: unknown and unavailable configs exit 2 with a reason.
$bin/sn-cxx no-such-config "$st/fma_witness.cpp" -o "$tmp/x" 2> "$tmp/unk.err"
rc=$?
if [ $rc -eq 2 ] && grep -q '^sn-cxx: unavailable: no-such-config: unknown config' "$tmp/unk.err"; then
    note "sn-cxx unknown config exits 2" ok
else
    note "sn-cxx unknown config exits 2 (rc=$rc)" FAIL
fi

# sn-matrix on planted run.sh files.
printf '#!/bin/sh\necho "VIOLATION: planted failure in $1"\nexit 1\n' > "$tmp/fail.sh"
printf '#!/bin/sh\nexit 0\n' > "$tmp/pass.sh"
printf '#!/bin/sh\necho "error: planted build error" >&2\nexit 2\n' > "$tmp/build.sh"
printf '#!/bin/sh\nkill -ABRT $$\n' > "$tmp/crash.sh"
printf '#!/bin/sh\necho "x.cpp:1:1: runtime error: planted"\nexit 1\n' > "$tmp/ub.sh"
chmod +x "$tmp"/*.sh

$bin/sn-matrix "$tmp/fail.sh" gcc-O2 clang-O2 > "$tmp/m1" 2>&1
rc=$?
if [ $rc -eq 1 ] && [ "$(grep -c '^gcc-O2 *VIOLATION\|^clang-O2 *VIOLATION' "$tmp/m1")" -eq 2 ]; then
    note "sn-matrix reports VIOLATION for a failing run.sh" ok
else
    note "sn-matrix reports VIOLATION for a failing run.sh (rc=$rc)" FAIL; cat "$tmp/m1"
fi
$bin/sn-matrix "$tmp/pass.sh" gcc-O2 clang-O2 > "$tmp/m2" 2>&1
rc=$?
if [ $rc -eq 0 ] && [ "$(grep -c '^gcc-O2 *pass\|^clang-O2 *pass' "$tmp/m2")" -eq 2 ]; then
    note "sn-matrix reports pass for a passing run.sh" ok
else
    note "sn-matrix reports pass for a passing run.sh (rc=$rc)" FAIL; cat "$tmp/m2"
fi
$bin/sn-matrix "$tmp/build.sh" gcc-O2 > "$tmp/m3" 2>&1
rc3=$?
$bin/sn-matrix "$tmp/crash.sh" gcc-O2 > "$tmp/m4" 2>&1
rc4=$?
$bin/sn-matrix "$tmp/ub.sh" gcc-O2 > "$tmp/m5" 2>&1
rc5=$?
$bin/sn-matrix "$tmp/pass.sh" no-such-config > "$tmp/m6" 2>&1
if [ $rc3 -eq 0 ] && grep -q '^gcc-O2 *build-error' "$tmp/m3" && grep -q '^gcc-O2 *crash(rc=' "$tmp/m4" && \
   [ $rc5 -eq 1 ] && grep -q '^gcc-O2 *UB' "$tmp/m5" && grep -q '^no-such-config *n/a' "$tmp/m6"; then
    note "sn-matrix labels build-error, crash, UB, n/a" ok
else
    note "sn-matrix labels build-error, crash, UB, n/a" FAIL; cat "$tmp/m3" "$tmp/m4" "$tmp/m5" "$tmp/m6"
fi

# A "limited" config is skipped by default and runs when named.
host="$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)"
lim=$(awk '$2 == "limited" { print $1; exit }' "review/deps/$host/configs.txt")
if [ -n "$lim" ]; then
    $bin/sn-matrix "$tmp/pass.sh" > "$tmp/m7" 2>&1
    $bin/sn-matrix "$tmp/pass.sh" "$lim" > "$tmp/m8" 2>&1
    if grep -q "^$lim *skipped" "$tmp/m7" && grep -q "^$lim *pass" "$tmp/m8"; then
        note "sn-matrix skips limited $lim unless named" ok
    else
        note "sn-matrix skips limited $lim unless named" FAIL; cat "$tmp/m7" "$tmp/m8"
    fi
fi

# House rule: ASCII only in everything the harness ships.
if LC_ALL=C grep -rln "$(printf '[\200-\377]')" review/harness > "$tmp/nonascii" 2>/dev/null; then
    note "harness files are ASCII only" FAIL; cat "$tmp/nonascii"
else
    note "harness files are ASCII only" ok
fi

if [ $fail -eq 0 ]; then
    echo "SELFTEST: PASS"
    exit 0
fi
echo "SELFTEST: FAIL"
exit 1

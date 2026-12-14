import sys

p = sys.argv[1] + '/review/harness/selftest/run.sh'
s = open(p).read()

old = '''# The probe also holds in C++26, where constexpr exceptions exist (GCC 16).'''
new = '''# The contraction override works where the target has a fused multiply-add (aarch64).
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
    "$tmp/ua" > "$tmp/ua.out" 2>&1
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
        "$tmp/fz_$t" 20 > "$tmp/fz_$t.out" 2>&1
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

# The probe also holds in C++26, where constexpr exceptions exist (GCC 16).'''
assert old in s
s = s.replace(old, new, 1)

old = '''# House rule: ASCII only in everything the harness ships.'''
new = '''# A "limited" config is skipped by default and runs when named.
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

# House rule: ASCII only in everything the harness ships.'''
assert old in s
s = s.replace(old, new, 1)
s = s.replace('''# Exits 0 only if every check passes in gcc-O2 and clang-O2. A build failure, a crash, a
# missing check line or an sn-cxx exit 2 is a failure. Prints "SELFTEST: PASS" or "SELFTEST: FAIL".''',
'''# Exits 0 only if every check passes in gcc-O2 and clang-O2 (plus a few single-config checks:
# C++26 probe, gcc-ubsan assumption trap, contraction override, fuzz plants). A build failure, a
# crash, a missing check line or an sn-cxx exit 2 is a failure. Prints "SELFTEST: PASS" or
# "SELFTEST: FAIL".''')
open(p, 'w').write(s)
print('ok')

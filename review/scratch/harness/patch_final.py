import sys

root = sys.argv[1]


def patch(path, pairs):
    p = root + '/' + path
    s = open(p).read()
    for old, new in pairs:
        assert old in s, (path, old[:70])
        s = s.replace(old, new, 1)
    open(p, 'w').write(s)


# Selftest: gcc-noexcept runtime path, C++26 probe on both clangs.
patch('review/harness/selftest/run.sh', [
    ('''# sn-cxx: unknown and unavailable configs exit 2 with a reason.''',
     '''# The probe in C++26 on Apple Clang and Clang 23 (compile-time static_asserts).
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
if grep -q '^gcc-noexcept \\(ok\\|limited\\)' "review/deps/$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)/configs.txt"; then
    run_tu gcc-noexcept noexcept_path SELFTEST-NOEXCEPT 1
fi

# sn-cxx: unknown and unavailable configs exit 2 with a reason.'''),
])

# fuzz/run.sh: per-run work dir unless SN_FUZZ_DIR is set; exit 1 only for a reported violation.
patch('review/harness/fuzz/run.sh', [
    ('''# Work dir: $SN_FUZZ_DIR/<target>.<config> (default ${TMPDIR:-/tmp}/sn-fuzz): corpus/ and artifacts/.
# SN_FUZZ_SKIP="C.X.Y.1,..." disables the checks of known findings.
# Exit 0: no violation; 1: a violation (printed with "VIOLATION:"); 2: build or setup problem.''',
     '''# Work dir: a fresh temp dir per run (kept, path printed), so concurrent runs never share a
# binary; set SN_FUZZ_DIR to reuse $SN_FUZZ_DIR/<target>.<config> (corpus/, artifacts/) across runs.
# SN_FUZZ_SKIP="C.X.Y.1,..." disables the checks of known findings.
# Exit 0: no violation; 1: a violation ("VIOLATION:" line or a sanitizer report); 2: build or setup
# problem; 3: the fuzzer failed in another way (see the work dir).'''),
    ('''work="${SN_FUZZ_DIR:-${TMPDIR:-/tmp}/sn-fuzz}/$target.$cfg"
mkdir -p "$work/corpus" "$work/artifacts"''',
     '''if [ -n "${SN_FUZZ_DIR:-}" ]; then
    work="$SN_FUZZ_DIR/$target.$cfg"
else
    work=$(mktemp -d "${TMPDIR:-/tmp}/sn-fuzz.$target.$cfg.XXXXXX") || exit 2
fi
mkdir -p "$work/corpus" "$work/artifacts"'''),
    ('''if [ "$cfg" = clang-fuzz ]; then
    "$work/bin" -max_total_time="$secs" -artifact_prefix="$work/artifacts/" -print_final_stats=1 "$work/corpus"
else
    "$work/bin" "$secs" "${SN_FUZZ_SEED:-20261211}"
fi
rc=$?
echo "fuzz: $target in $cfg for ${secs}s: exit $rc (work dir $work)"
[ $rc -eq 0 ] && exit 0
exit 1''',
     '''# The fuzzer's output goes to the terminal and to $work/fuzz.log.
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
exit 3'''),
])

# exhaustive/run.sh: default output is a temp dir; the reported run is kept in exhaustive/results.
patch('review/harness/exhaustive/run.sh', [
    ('''# Output: $SN_SWEEP_OUT (default review/harness/exhaustive/results)/<config>/<mode>-<type>.txt and
# summary.txt (the lines printed here).''',
     '''# Output: $SN_SWEEP_OUT/<config>/<mode>-<type>.txt and summary.txt (the lines printed here).
# SN_SWEEP_OUT defaults to a fresh temp dir. The run reported in EXHAUSTIVE.md is in
# review/harness/exhaustive/results; do not overwrite it.'''),
    ('''out=${SN_SWEEP_OUT:-review/harness/exhaustive/results}''',
     '''out=${SN_SWEEP_OUT:-$(mktemp -d "${TMPDIR:-/tmp}/sn-sweeps.XXXXXX")}
echo "results: $out"'''),
])

patch('review/harness/HARNESS.md', [
    ('''`SN_SWEEP_OUT` redirects the results (default `exhaustive/results/`, which holds the reported run). |''',
     '''results go to `SN_SWEEP_OUT` (default: a fresh temp dir; `exhaustive/results/` holds the reported run and must not be overwritten). |'''),
    ('''A standalone binary replays an input with `<bin> --replay <hex bytes>`. Work dir `${SN_FUZZ_DIR:-$TMPDIR/sn-fuzz}`. |''',
     '''A standalone binary replays an input with `<bin> --replay <hex bytes>`. Each run gets its own temp work dir (printed); `SN_FUZZ_DIR` keeps a persistent corpus. Exit 0 clean, 1 violation or sanitizer report, 2 build problem, 3 other fuzzer failure. |'''),
])

patch('review/harness/exhaustive/EXHAUSTIVE.md', [
    ('''Reported run: `sh review/harness/exhaustive/run.sh gcc-O2 clang-O2` on 2026-12-11, darwin-arm64''',
     '''Reported run: `SN_SWEEP_OUT=review/harness/exhaustive/results sh review/harness/exhaustive/run.sh gcc-O2 clang-O2`
on 2026-12-11, darwin-arm64'''),
    ('''(`strict u8`) reported mismatches, in both gcc-O2 and clang-O2. So every family above can report.''',
     '''(`strict u8`) reported mismatches, in both gcc-O2 and clang-O2. That proves every family can report
except the throwing unary operators (`thr_op` for `- ++ --`) and `thr_postfix`, which carry no planted
fault; they use the same `note()` and comparison helpers as the planted families.'''),
])
print('ok')

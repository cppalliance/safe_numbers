# Remediation status

## 2026-12-15 Session 1 preflight

- Fetched `origin` in charconv (e869922), random (2c337ba), core (172dba2), int128 (683c05e),
  int256 (3a8be89), decimal (a9b0e77c). All 23 upstream defects confirmed on `origin/develop` by
  symbol (ledger section 1).
- No loaded settings file denies edits or commits (user settings: one PreToolUse hook scoped to
  `cir-security`; no deny or ask rules).
- Created `review/remediation/` (`LEDGER.md`, `STATUS.md`, `bin/`, `baseline/`).
- Worktrees: `random-k18` (`sn-k18-uniform-int-lower-bound`, upstream origin), `core-k09`
  (`sn-k09-rotl-int-min`, upstream mborland), detached baselines `random-base`, `core-base`,
  `charconv-base`. Built Boost.Test `unit_test_framework` for g++-16 and Apple clang 21 in
  `sn-remediation/_deps/boost_test/`; smoke test `test_uniform_int_distribution.cpp` passes on both
  at C++14 against `random-base`.

## 2026-12-15 Session 1 Wave 0 (pilot)

Spawned: A (`snfix-impl`, Random K-18), C (`snfix-impl`, Core K-09), B (`snfix-impl`, `jam-suite.sh`
and baselines).

- A, K-18: `87ad346` reproducer (`test/github_issue_uniform_int_lower_bound.cpp`, 8 cases, builtin
  types, custom 8-bit engine), `d15a79d` fix (early return adds `min_value` through
  `random::detail::add`). G1: red 14 errors on g++-16 and Apple clang at C++11/14/20, green after.
  G2: test_uniform_int*, test_old_uniform_int*, test_uniform_smallint* identical to baseline at
  C++14/20. Review test K-18 passes against the worktree, fails (4 errors) against `random-base`.
  No sibling sites.
- C, K-09 Core: `9b2baf8` reproducer (`bit_rotate_int_min_test.cpp` run, `_cx` compile), `b006a14`
  fix (`0u - static_cast<unsigned>( s )`). G1: `_cx` rejected on both compilers at C++14/20, UBSan
  "negation of -2147483648" at runtime; green after. G2: all 22 bit_* entries identical to baseline
  at C++03/11/14/20 on both compilers. Review test K-09 minus its u128 lines compiles against the
  worktree and fails against `core-base`. A plain runtime build cannot go red (expected).
- G5 (`snfix-review`): no confirmed defects on either branch. Concerns, none blocking: K-18 changes
  the draw sequence of full-width signed ranges from narrower engines (uniform either way; PR text
  must say so); Core's plain runtime test cannot go red (UBSan and `_cx` only); `_cx` has no 128-bit
  case; the Random test name mimics `github_issue_NNN` without a number; optional float-engine case.
  Not changed: the plan fixes each upstream branch at two commits (reproducer, fix) and forbids
  amend/rebase, so the rename and optional cases are left for Matt (listed in the session summary).
  Process change for Wave 1: new upstream test names must not use the `github_issue_` prefix.
- B, runner: `bin/jam-suite.sh` (POSIX sh executor), `jam-plan.py` (Jamfile to plan), `jam-diff.py`,
  `jam-docker.sh`, `record-baselines*.sh`, `README.md`. 22 baselines recorded (ledger section 6).
  Self-checks: statement count reconciliation, a 35-entry synthetic root covering every status,
  shadowing check with `-M`, compile-fail log audit (caught and fixed a `-Werror` false match),
  determinism rerun, container runs (dash, busybox).
- G3 (orchestrator) for the pilots: Random k18 at C++11/14/20 and Core k09 at C++03/11/20 on g++-16
  and Apple clang: 0 regressions, 0 changes; only the new tests added (pass). Both branches
  `committed`.
- Process outcome: no change needed to the plan beyond the test naming rule above.

## 2026-12-15 Session 1 Wave 1 (Charconv)

Committed Wave 0 as `1cbcd8ec`. Spawned three `snfix-impl`: A K-15 then K-27 (A creates the
stacked `charconv-k27` worktree from the K-15 tip), B K-16 (plus the plan-named `roundtrip.cpp` hex
edit; G4 s390x and i386), C K-28, K-52, K-51 (G4: K-28 s390x and i386, K-51 i386; K-51 huge-buffer
check opt-in in b2 and CMake). Implementers run host G3 per branch with `jam-suite.sh --jobs 5`.
- Implementers' results: K-28 (c8cd817, af6ace1), K-52 (3f9cb12, a847182, 62cb1e4: third commit
  trims constexpr steps), K-51 (a24ff14, e3ca550), K-15 (6832f9f, af21ab9), K-27 (e0f1b22, fb1fc45,
  7fafbd2: third commit fixes a duplicate specialization on ppc64le ieeelongdouble), K-16 (cb6a39b,
  087f5a7). Host G3 0 regressions on every branch except K-16, whose fix breaks
  `from_chars_float.cpp` `simple_hex_scientific_test` (it pinned the decimal misreading). Orchestrator
  ruling: correct the two expected values (`ldexp(80427, -26)`, `ldexp(4660, -22)`) as K-16 commit
  031b2e5; host G3 then 0 regressions. Flagged for Matt (ledger section 4).
- Charconv -O3 CI floor baselines recorded with new `bin/ci-floor.sh` (10 configurations, 0 fail).
- G5 part 1 (K-28, K-52, K-51): K-52 clean. K-51 confirmed defects: the hex path still overflowed
  int (`total_buffer_length` in `to_chars_hex`, crash with a buffer of exactly INT_MAX bytes) and the
  fix added four long long to int narrowings in floff.hpp branches only MSVC C++14 compiles (C4244
  /WX). K-28 concern: the long double test checks only sign symmetry. Resolution: K-51 b2efd57
  (local long long length in `to_chars_hex`, opt-in hex cases red on base and green, four casts,
  all-cache instantiation probe 0 warnings, output hash unchanged, host G3 0 regressions); K-28
  d63de8c (test comment states what it checks). Four pre-existing leads recorded, the worst a heap
  overflow in long double fixed with precision INT_MAX (ryu_generic_128.hpp).
- An implementer's broad `pkill` to restart its own runs was denied by the permission classifier;
  no other agent's run was affected (it reran at --jobs 5).
- G5 part 2 (K-15, K-27): K-15 clean. K-27 confirmed: the new test did not compile where long double
  is unsupported (ppc64le IBM128); negative signaling NaN of __float128/128-bit long double now
  copied an uninitialized byte (pre-existing sign double count, newly exposed); concern: 5.1 KB
  frame on every long double call. Resolved in 2f7331f and 0dd2dab (host G3 0 regressions; x64,
  arm64 containers green; frames back to base size on the direct path).
- G5 part 3 (K-16): confirmed: C4127 in the new test (MSVC CI), out-of-bounds read for last < first
  (regression vs base), 16-bit round trip coverage removed beyond need; concerns: 16-bit doc
  wording, Allman. Resolved in f00d3b1, 9937a92, 73766c2 (host G3 0 regressions; i386, s390x).

## 2026-12-15 Session 1 Wave 2 (Charconv CI floor)

- Scratch branch `sn-remediation-all` in `charconv-all` (no upstream, never pushed): no-ff merges
  of k27 (contains k15), k16, k28, k52, k51; only conflicts were `test/Jamfile` appends.
- `ci-floor.sh` at -O3 (g++ 9.4 x64, g++ 13.3 arm64, g++ 14.2 i386, g++-16, Apple clang; c++11
  and c++20, gnu2a for g++ 9.4): 0 regressions in all 10. One new-test failure:
  `to_chars_float_exact_fit` on g++ 9.4 gnu2a with quadmath (g++ 9's libstdc++ does not specialize
  `numeric_limits<__float128>`, so `infinity()` is 0 and the K-27 test's unconditional infinity
  case fails). Sent back to A as a K-27 test fix.
- safe_numbers review tests against the merged tree (g++-16 c++20): K-15, K-16, K-27, K-28 pass;
  K-52 compiles on Apple clang; K-51 review test and the opt-in huge test pass.
- K-27 31ad724 (test: infinity gated on `has_infinity`) merged into `sn-remediation-all`; g++ 9.4
  gnu2a -O3 rerun: 0 regressions, all 6 new tests pass.
- Wave 2 G5 (follow-ups and merged tree): no open defect (the infinity test defect was already fixed
  by 31ad724). Merged `to_chars_float_impl.hpp` = K-27 + K-28 hunk + K-51 hunk, each check present
  once; MSVC /W4 clean on src for 19.30 x86 and latest x64 (CE); x64 g++ 14 gnu++23 -O3 with
  quadmath runs all 7 new/changed tests green (the CI floor has no C++23 or g++ 14 quadmath
  configuration). Concerns sent to A as one last K-27 commit: new -Wsign-conversion at
  `char temp[Size]`, explicit __float128 non-finite values for GCC < 14, tighter NaN text check.
  2f7331f also fixes a pre-existing explicit-precision defect: PR text (ledger).
- K-27 f70fd67 (size_t Size; explicit __float128 non-finite values for GCC < 14; sign and exact sNaN
  text checks) merged; full CI floor rerun at 6692966: 10 configurations, 0 regressions, 0 fail, all
  6 new tests pass. Host G3 on k27 tip: 0 regressions (c++11, c++20, both compilers).

## 2026-12-15 Session 1 close

All 8 Session 1 upstream branches are `committed` (ledger section 1): Random K-18, Core K-09,
Charconv K-15, K-27 (stacked on K-15), K-16, K-28, K-52, K-51. Nothing pushed (`ls-remote` shows no
`sn-*` head on charconv origin, random origin, core origin or core mborland). Random and Core
in-flight checkouts unchanged.

Needs Matt:
1. Charconv in-flight checkout moved from `overflow` (aa2bcaf) to `develop` (e869922) at 22:07:39 by
   a `checkout -B develop <sha>` (reflog "branch: Reset to e869922..."). Not attributable to any agent
   report; `overflow` is intact and merged into develop, tree clean. Left as is.
2. Commit counts above the plan's two: K-52 (3: test trim for MSVC constexpr steps), K-27 (8 on top of
   K-15's 2: duplicate specialization fix, G5, CI-floor and C++23 follow-ups), K-16 (6: expectation correction,
   G5 follow-ups), K-28 (3: test comment), K-51 (3: G5 hex overflow and casts). Squash before PRs if
   wanted; every follow-up is listed in the ledger.
3. Existing test edits: Charconv `from_chars_float.cpp` expectations corrected (orchestrator ruling,
   not named by the plan) and the plan-named `roundtrip.cpp` hex edit (ledger section 4).
4. PR texts: K-18 changes seeded output of full-width signed ranges from narrower engines; K-27's
   2f7331f also fixes a pre-existing explicit-precision sNaN defect; K-16 edge behavior changes
   (`0x1p3`, `.` and `-` alone, malformed exponent) match std::from_chars.
5. Random test name `github_issue_uniform_int_lower_bound.cpp` has no issue number.
6. Not verified locally: MSVC runs (CE compile checks only for parts of K-09, K-16, K-27, K-51),
   K-52's constexpr step count on MSVC and clang-win.
7. Pre-existing Charconv defects found (ledger section 5), most severe first: heap overflow in long
   double `fixed` with precision INT_MAX (ryu_generic_128.hpp); printf fallback `format[14]` overflow
   and ptr past last; inf/NaN in `fixed` without precision print garbage digits for float/double
   (reachable from safe_numbers f32/f64); ryu general format truncates fractions for long double,
   __float128 and 16-bit types; binary128 hex subnormals wrong; long double/__float128
   explicit-precision overruns. Each needs its own upstream branch if Matt wants them fixed.
8. Attribution trailers: K-16's first two commits (cb6a39b reproducer, 087f5a7 fix) have no
   `Co-Authored-By` or `Claude-Session` trailers; every other Session 1 commit on the 8 branches has
   both. No one amends, so adding them is Matt's call (or at squash time).
9. Every Charconv branch appends its test at the same place in `test/Jamfile`, so each PR after the
   first has a trivial Jamfile conflict.
10. The 11 upstream-dependent safe_numbers tests are not in `SN/test` yet; the Session 3
    orchestrator copies them (plan 2.3).

Close-out checks (after the advisor pass):
- Charconv checkout move: no agent transcript of this session contains `checkout -B`, `switch -C`,
  `branch -f develop` or `update-ref`, and none ran a mutating git command on `libs/charconv`; the
  move came from outside this session's agents. Session 2 briefs keep the explicit rule.
- safe_numbers' existing Charconv and Random users (test_float_charconv, test_{un,}signed_charconv,
  test_{un,}signed_bounded_charconv, test_{un,}signed_random, test_bit, examples/charconv,
  examples/random) built with the Jamfile warning flags as errors at c++20 -O2 on g++-16 and Apple
  clang against `charconv-base`+`random-base` and against `charconv-all`+`random-k18`: all pass on
  both; example and test_float_charconv output byte-identical.
- The 11 upstream-dependent safe_numbers tests (plan 2.3) are not copied to `SN/test` yet: the
  Session 3 orchestrator does it with its first `test/Jamfile` edit (commented lines naming the
  upstream branch); Session 5 Wave 1 C builds them against their worktrees.
- For Matt: every Charconv branch appends its test at the same place in `test/Jamfile`, so each PR
  after the first has a trivial Jamfile conflict.
- Scoped review of f70fd67: clean (MSVC 19.30/latest x86/x64 and clang-cl /W4 /WX 0 warnings; the
  ternary does not trip C4127, an `if` would on 19.30). Blocking finding outside f70fd67: the K-27
  test's 16-bit sweeps failed at random at C++23 on x86-64 GCC (printf fallback passes `_Float16`
  through varargs; pre-existing, lead recorded). K-27 9352b22 drops the 16-bit finite sweeps (keeps
  16-bit non-finite). Merged tree at c03ab93, new C++23 configurations (host g++-16, x64 g++ 14):
  0 regressions vs new c++23 baselines. Test-only change compiled only at C++23, so the c++11/c++20
  CI floor results at 6692966 stand.

## 2026-12-16 Core and Random CI floor

`bin/ci-floor.sh` generalized (CI_STDS, CI_GCC9_GNU, CI_TESTLIB, CI_TIMEOUT); Boost.Test built for
the three containers in `_deps/boost_test`. Core base 172dba2 vs `core-k09` (c++11, c++20) and Random
base 2c337ba vs `random-k18` (c++14, c++20) at -O3 on g++ 9.4 (c++2a), g++ 13.3 arm64, g++ 14.2
i386, g++-16 and Apple clang 21: 20 diffs, 0 regressions, 0 fail on either side; only the new tests
added (Core: `bit_rotate_int_min_test` run and `_cx` compile; Random:
`github_issue_uniform_int_lower_bound`). Core skips 12 entries in every configuration (4 need
boost_serialization, 8 need shared or local libs). K-18 and K-09 rows now read "G3 host, G3 CI
floor". Baselines in ledger section 6.

Close-out checks (2026-12-16):
- Tracking: every `sn-k*` branch tracks its own same-named branch (`origin/sn-k*` in charconv and
  random, `mborland/sn-k09-rotl-int-min` in core); `sn-remediation-all` has no upstream. Worktree
  tips match the ledger (random-k18 d15a79d, core-k09 b006a14, k15 af21ab9, k27 9352b22, k16
  73766c2, k28 d63de8c, k52 62cb1e4, k51 b2efd57, all c03ab93), all clean.
- Commit counts from each base: K-18 2, K-09 2, K-15 2, K-27 8 on top of af21ab9, K-16 6, K-28 3,
  K-52 3, K-51 3.
- Core older floor: Core CI runs back to gcc-4.4 c++98. Ran core-base vs core-k09 at -O3 on g++ 9.4
  c++03 and g++ 5.5 armv7 (`gcc:5` image) c++03 and c++11: 0 regressions, only the two new tests
  added. g++ 5.5 fails 22/24 run entries on both sides, all `GLIBCXX_3.4.21 not found` (the image's
  loader picks the system libstdc++); identical fail sets on base and branch. gcc 4.x not run.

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

## 2026-12-16 Session 2 preflight

- Fetched `origin` in int128, int256, decimal: `origin/develop` unchanged since Session 1 (int128
  683c05e, int256 3a8be89, decimal a9b0e77c). All 15 defects re-confirmed by symbol on each
  `origin/develop`: `static_cast<unsigned>(-s)` in `bit.hpp` rotl/rotr, `static_cast<char>(*t_first++)`
  and the `putback` loop in `iostream.hpp`, `padding_digits * 10` in `format.hpp` and
  `fmt_format.hpp` (Decimal: the vendored copy under `detail/int128/`).
- In-flight checkouts at start: int128 `554` (9a890da), int256 `vector` (8b9b0ad, upstream gone),
  decimal `develop` (a9b0e77c; the plan named `master`). Not touched.
- Base worktrees (detached, never edited): `int128-base` 683c05e, `int256-base` 3a8be89,
  `decimal-base` a9b0e77c. `bin/record-baselines.sh` now takes int128, int256, decimal (C++14 and
  C++20); host baselines recording in the background.
- Plans: int128 108 entries (2 abseil benchmarks skipped, `has_absl_support`), int256 119, decimal 298.
  Decimal's PCH block (`feature.feature`, `if`, `cpp-pch`) is not translated: tests build without
  the force-included `pch.hpp` on base and branch alike (check the baseline for a fail-build block).
- CI floors for Wave 3: int128 and int256 drone go back to GCC 5 (ubuntu 16.04) and clang 5;
  decimal to GCC 8 and clang 6. Local old images: `gcc:5`, `gcc:6` (arm32), `gcc:7`, `gcc:8` (arm64).
- Wave 1 worktrees: `int128-k17`, `int128-k50`, `int128-k09` (`--no-track`, branch remote origin,
  merge `refs/heads/<same>`). Stacked `int128-k29` and `int128-k49` are created by their
  implementers from the K-17 and K-50 tips.

## 2026-12-16 Session 2 Wave 1 (Int128)

Spawned three `snfix-impl`: A K-17 then K-29 (`iostream.hpp`; K-29 semantics table against
`num_get` on libstdc++ and libc++, stop on any existing test that pins putback), B K-50 then K-49
(`format.hpp`, `fmt_format.hpp`, `format.adoc`; real `L` grouping with a custom numpunct case,
dynamic width bound, `c` range, C++2c, fmt 11.0 and 12.2), C K-09 then behavioral probes of the five
defects against `int128-base`, `int256-base`, `decimal-base` (Decimal reachability).
- Baselines done (ledger section 6): int128 106 pass / 2 skipped, int256 119 pass, decimal 289 pass
  with 4 harness or base failures on every config (3 need compiled Charconv, `statistics`) and a
  flaky `test_cmath` on g++-16 c++14. No fail-timeout. The untranslated PCH costs nothing (no
  fail-build block).
- C, K-09 Int128: be8f052 (tests `test_bit_rotate_int_min.cpp` run, `_cx` compile), c419a88 (fix).
  G1 red: `_cx` rejected on both compilers at C++14/20, clang UBSan negation; g++-16 UBSan does
  not instrument this negation. G3 host: 0 regressions, 4 configs. Probes: all five defects present
  in Int256 and in Decimal's copy (ledger section 2). Decimal's copy of `format.hpp` and
  `fmt_format.hpp` is not included anywhere (K-49, K-50 unreachable there); `bit.hpp` and
  `iostream.hpp` reach users through public `boost/decimal/uint128_t.hpp`.
- C resumed early on Wave 2 C (K-09 into `int256-k09` and `decimal-k09`), since A and B are still on
  Wave 1.
- A, K-17 (ae952fe, 7d46962) and K-29 (182a184, b27b978, stacked on K-17): G1 red/green on g++-16
  and Apple clang at C++14/20, G2, G3 host 0 regressions, MSVC 19.50 on CE. K-29 semantics table
  against num_get (identical on libstdc++ and libc++) in the A report, summarized in the ledger row.
  No existing test edited. Both fix commits also touch `release_notes.adoc` (as will other branches:
  trivial PR conflicts for Matt).
- G5 for K-09, K-17, K-29 started before B finishes, so the Wave 2 ports start from a reviewed design.
- G5 part 1 (K-09, K-17, K-29): K-09 and K-17 clean. K-29 confirmed: (1) the `catch (...)` around
  the extraction swallows glibc's `abi::__forced_unwind` (pthread_cancel of a thread blocked in
  `>>` aborts: exit 134; builtins and K-17 tip cancel cleanly); (2) on GCC 5 the inner
  `catch (const std::ios_base::failure&)` misses the old-ABI type, so with `exceptions(badbit)` the
  failure escapes instead of the streambuf's exception. Concern: no throwing-streambuf test. Leads
  recorded: base selection vs num_get, GCC 16 module TU-local `mini_to_chars_buffer_size`, overflow
  stores 0. Verified by the reviewer: 44 narrow and 16 wide inputs against num_get on both
  libraries, gcc 5/6/7 and g++ 9.4 stream tests at C++14, sanitizers, clang 23 module consumer.
- A resumed: K-29 follow-up commit (forced_unwind under `__GLIBCXX__` with `<cxxabi.h>` in the GMF,
  inner `catch (...)`, throwing-streambuf test, narrowed stream.adoc wording), then Wave 2 A: K-17
  and K-29 ports into `int256-k17`/`decimal-k17` and stacked `int256-k29`/`decimal-k29`.
- C, Wave 2 C done: Int256 K-09 (584efda, 21d0e06) and Decimal K-09 (da25f34a, 5922e5c3), each a
  two-line fix identical in form to Int128's, run + `_cx` compile tests, G1 red/green both
  compilers C++14/20, G3 host 0 regressions on 4 configs each. C idle.
- B, K-50 (77cd477, 26ae870) and K-49 (f5d19e3, f7651dd, stacked on K-50): G1 red/green g++-16 and
  Apple clang C++20/2c (UBSan for K-50), G2, G3 host 0 regressions (K-49 also with {fmt} on the
  include path), arm64/i386 containers, MSVC 19.50 on CE, fmt 11.0.0/11.0.2/12.2.1, clang 23
  module consumer. Choices for Matt: `c` with sign/`#`/`0` rejected (libc++) where libstdc++
  accepts; degenerate numpunct groupings follow libstdc++ (libc++ hangs). f7651dd corrects two
  assertions of its own reproducer commit. CI's libfmt (8.1 to 10.1) never reaches the {fmt} path.
- G5 part 2 started: K-50, K-49 (Int128) and the K-09 ports (Int256, Decimal).
- A, Task 1: Int128 K-29 follow-up be5a9fd (forced_unwind, GCC 5 inner catch, throwing-streambuf
  test, narrowed docs); probes red before, green after; G3 0 regressions.
- A, Wave 2 A: Int256 K-17 (a3b20f7, f31dc2c), Decimal K-17 (2f83f6da, 65ce1a4d), Decimal K-29
  (cbc88d11, 54afc7d9): G1/G2/G3 clean. Int256 K-29 stopped at its reproducer 04b222e: two
  assertions of Int256's own `test_stream.cpp` pin overflowing digits left unread. Orchestrator
  ruling (flagged for Matt, ledger section 4): change them to consumed, as num_get and Int128 K-29;
  A resumed to commit the fix with that edit.
- Container note from A: bind mounts of `$B`/`$WT` at their own paths failed for the subagent;
  mounting `/Users/mattborland/Documents` as `/docs` worked. Check before Wave 3.
- A: Int256 K-29 fix 9204706 (with the two ruled assertions), G1/G2/G3 clean, containers and probes green.
- G5 part 2: K-50 Int128, K-09 Int256 and K-09 Decimal clean. K-49 confirmed: (1) builtin-only rows
  in `test_format_specs.cpp` (e.g. bool width -> format_error) fail on MSVC 19.29 (VS2019 STL accepts
  it; Drone runs msvc-14.2): drop rows that test the standard library; (2) the two compile-fail entries
  fail vacuously below C++20 (no `<format>`): add `[ requires cxx20_hdr_format ]`; (3) docs and
  comments claim builtin parity that does not hold. Concern: width argument type not checked at
  compile time (`check_dynamic_spec_integral` on g++-16 C++2c, `check_dynamic_spec` in {fmt}).
  Owner decision asked: `c` with sign/`#`/`0` (standard letter and libstdc++/{fmt} accept; libc++ and
  MSVC reject). B resumed on Wave 2 B part 1 (K-50 into Int256, Decimal) meanwhile.
- Matt (2026-12-16): `c` with sign, `#` or `0` is accepted and ignored (standard wording, libstdc++),
  in the std and {fmt} headers, for Int128, Int256 and Decimal. B queued: Int128 K-49 follow-up
  (decision, drop builtin-only rows, `requires cxx20_hdr_format` on the compile-fail line, compile-time
  width-type check, docs parity wording, examples.adoc), then the K-49 ports (stacked on the K-50 ports).
- G5 part 3 (be5a9fd, Int256 K-17/K-29, Decimal K-17/K-29): be5a9fd fixes both part-1 defects;
  ports byte-identical to Int128 on 63 narrow, 21 wide and 252 bounds inputs. Confirmed: (1) Int256
  9204706's `peek` local `wide` shadows `test/oracle.hpp`'s `using wide`, `-Werror=shadow` in
  `test_stream.cpp` on GCC 8 to 12 (CI break; latent in Int128 and Decimal); (2) decimal-k17's new
  wide test instantiates the old memcpy branch, `-Werror=array-bounds` on GCC 8 C++14. Concerns:
  Decimal K-17 alone leaves the stream good on wide letters (merge with K-29), two still-valid
  assertions dropped from Decimal's own K-17 test, stale Int256 comment. A resumed for follow-ups;
  decimal-k29 gets the decimal-k17 follow-up by a `merge --no-ff` (no rebase).
- A follow-ups: int128-k29 7f80d97, int256-k29 c77b830 (rename `wide` -> `as_char`; Int256 stale
  comment), decimal-k17 86c7ce04 (element-by-element narrowing), decimal-k29 3ff90124 (merge of
  decimal-k17) + fd0833c3 (rename, two restored assertions). Stream tests pass in gcc:5/7/8/11/12;
  G3 host 0 regressions on every branch. Orchestrator check: char extraction through the Decimal copy
  compiles with Decimal's gcc flags (`-Wuseless-cast`) on k17 and k29. Decimal stash list and
  in-flight checkout unchanged. To check in Wave 3: CLAUDE.md in-function comment length (some new
  comments run 4 to 6 lines, e.g. decimal-k17 86c7ce04).
- B, Wave 2 B: K-50 ports (Int256 45f5f83, 6f6ae6c; Decimal 48b54316, 94ba0299), Int128 K-49
  follow-up 08a386c (owner decision on `c`, G5 part 2 items), K-49 ports (Int256 79cc8ee, 12546f0;
  Decimal d8f49332, 8a3b9fec). G1/G2/G3 host 0 regressions everywhere, fmt 11.0.0/11.0.2/12.2.1,
  MSVC 19.29 and 19.50 on CE. Decimal K-49 makes the copy's two format headers the macro transform
  of the final Int128 ones, which also brings the upstream `{:#o}` zero fix (PR text). Decimal {fmt}
  runs need fmt as `-isystem` (fmt 12.2.1 trips Decimal's `-Wuseless-cast`).
- G5 part 4 started (K-50 ports, 08a386c, K-49 ports); Wave 3 merged scratch branches started in
  parallel.
- Matt (2026-12-16): the Decimal `{:#o}` zero fix goes on its own branch. Created `decimal-octal`
  (`sn-int128-format-octal-zero`, origin/develop); B ports Int128 997b8f2 there (reproducer, fix),
  then merges it into decimal-k49 (K-49 stacked on it; no rewrite). Reviewer told. `decimal-all`
  must re-merge decimal-k49 before the Decimal CI floor starts.
- Wave 3: merged scratch branches `sn-remediation-all` (no upstream) in `int128-all`, `int256-all`,
  `decimal-all` (k09, k29, k49 tips, no conflicts). CI floor driver running: base (recorded as
  baseline) then all, int128, int256, decimal; CI_STDS="14 20", CI_GCC9_GNU=0, -O3.
- G5 part 4 (int128 08a386c; int256-k50/k49; decimal-k50/k49): no functional defect. Ports match final
  Int128 on the full spec grid (0 differing lines), MSVC 19.29/19.44 pass on CE, compile-time width
  check holds on g++-16 and fmt 11.0.0/11.0.2/12.2.1, Decimal tip headers equal the transform of 08a386c.
  Findings for one follow-up round (B): style on lines the branches added (int256-k49 restored to its
  braced/Allman base; int128-k49 lines from f7651dd; fmt tests `=` init in all three); docs (fmt `c`
  zero-pad and sign difference, bool/char width under fmt is a run-time error, examples.adoc wording);
  parity claims in test comments, Int256 stale "128-bit" comments; restore `{:c}` char_max/char_min and
  format_error rows with literal expectations. int256-k50 and decimal-k50: clean, reviewed.
- Octal branch: decimal-octal f118034a (reproducer), dafb6e6d (fix = Int128 997b8f2 hunks); merged into
  decimal-k49 as 8b08d129, which adds only the octal test and its Jamfile line over 8a3b9fec.
  decimal-all re-merged (5a5b3e27) before the Decimal floor phase.
- CI floor images (ubuntu-x64-2004, ubuntu-arm64, alpine-i386) have no {fmt}: every {fmt} test there
  passes vacuously. The {fmt} path is exercised only on the host (homebrew fmt) and in explicit gcc:8,
  gcc:11, gcc:12 runs with fmt 11.0.2/12.2.1.
- int128 floor `all` run (08a386c tips) green on every config; it predates the G5 part 4 follow-ups, so
  all three `*-all` runs are provisional: after the follow-ups, re-merge and run an all-only pass.
- G5 part 4 follow-ups (B): int128-k49 5fe3724, int256-k49 a7d9386, decimal-k49 343e181b. Style restored
  on branch-added lines, fmt tests braced, test comments no longer claim parity, `{:c}` value rows and
  the uint128{1234567} format_error row restored with literal expectations, docs: fmt `c` bullet and
  bool/char width under fmt, examples.adoc wording. G3 0 regressions on all three; gcc:8 C++14 with fmt
  11.0.2 builds and runs the fmt tests. decimal-all re-merged (0b272625) before its floor phase.
  G5 part 5 (af1cdbfe, resumed): scope check, old vs new tip sweep, MSVC 19.29 CE, transform identity, docs.
- G5 part 5: follow-ups clean, behavior unchanged (0 differing lines 08a386c vs 5fe3724, 12546f0 vs
  a7d9386, 8b08d129 vs 343e181b; the three libs still match), MSVC 19.29/19.44 12/12, gcc:8 + fmt
  11.0.2/12.2.1 44/44, Decimal headers = transform of 5fe3724. One defect: the new format.adoc {fmt} `c`
  bullet claims {fmt} rejects a sign or `#` with `c`; fmt 11/12 accept and ignore them for signed
  (orchestrator confirmed on fmt 12.2.1: `{:+c}`, `{: c}`, `{:#c}` of 65 give `A`); only zero-pad
  differs. Plus: brace `const auto end = mini_to_chars(...)` (f7651dd line) in Int128 and the Decimal
  transform; qualify the {fmt} compile-time sentence. Sent to B as a final small commit per branch.
- G5 part 5 follow-ups: int128-k49 6decf1c (doc bullet, compile-time qualifier, braced `end`),
  int256-k49 d59bc3f (docs), decimal-k49 502d213d (re-transform). Orchestrator checked the diffs. All 15
  K branches plus the octal branch are now `reviewed`. Final tips merged into int128-all 72ef9cf,
  int256-all 3c0ee30, decimal-all dba24b20 (Decimal floor phase not started yet, so it runs final code).
  Provisional int256-all floor: 129-130 pass, 0 fail on every config (base 119). floor2.sh queued: all-only
  rerun of int128-all and int256-all (prefix `-allf`) after floor.sh ends.
- Provisional floor (pre-follow-up tips): int128-all and int256-all 0 regressions vs base on all 10
  configs each (g++ 9.4, 13.3 arm64, 14.2 i386, g++-16, Apple clang; C++14 and C++20; -O3).
- Queued: floor2.sh (int128/int256 all-only rerun on final tips, prefix `-allf`), then floor3.sh
  (oldest CI compilers, -O3 C++14: gcc:5 armv7 for int128/int256 base and all; gcc:8 for decimal base
  and all), matching the drone floors (int128/int256 GCC 5, decimal GCC 8).
- Matt (2026-12-16), this session only: no testing on 192.168.1.167; clang4 is the only remote host. Not a standing rule.
- Floor moved in part to clang4 (Matt: only if faster; this session only). Emulated i386 on the Mac took
  ~3.6 h per Decimal pass. clang4 copies (no .git, `lib-rev` reads unknown/clang4-copy): int128-base
  683c05e, int128-all 72ef9cf, int256-base 3a8be89, int256-all 3c0ee30, decimal-base a9b0e77c,
  decimal-all dba24b20; Boost headers + libs/config/checks + runner under ~/snr; images
  clion/ubuntu-x64-2004 (amd64) and clion/alpine-i386 (386, g++ 14.2) loaded from the Mac; gcc:5 is
  amd64 5.5.0. Smoke: int128-base gcc9 C++14 on clang4 matches the Mac file entry for entry (108/108).
  clang4 runs i386 (base and all, C++14/20, all three libs) and gcc:5 (int128/int256, C++14), stems
  `*-c4*`, each diffed only against its own clang4 base. Containers `snr-<stem>`, --cpus 20, 3 chains.
  The local Decimal-all i386 run was stopped (subshell 94370, container b3c422d3f688); the Mac keeps
  g++ 9.4, arm64, g++-16, Apple clang and Decimal gcc:8 (floor4.sh).
- Wave 3 CI floor complete, final tips (int128-all 72ef9cf, int256-all 3c0ee30, decimal-all dba24b20),
  -O3: 0 regressions in every configuration. Mac: g++ 9.4 x64 (decimal), g++ 13.3 arm64, g++-16,
  Apple clang 21, c++14/c++20. clang4: g++ 14.2 i386 (all three, c++14/c++20), g++ 9.4 x64 (int128,
  int256), gcc 5.5 (int128, int256, c++14), gcc 8.5 (decimal, c++14). Decimal fail sets equal base.
  {fmt} is absent from every floor image (tests vacuous there); {fmt} was exercised on host and gcc:8/11/12.
  clang4 leftovers (not deleted): ~/snr (sources, runner, results), images clion/ubuntu-x64-2004,
  clion/alpine-i386, gcc:8 (pulled).

## 2026-12-16 Session 2 end

All 15 K branches plus `sn-int128-format-octal-zero` are committed locally and reviewed; none pushed;
every branch tracks origin/<same-name> for a PR into develop. In-flight checkouts unchanged (int128
`554`, int256 `vector`, decimal `develop` with stash@{0} cppcon). No extra/single_include edits.
For Matt: Int256 `test_stream.cpp` ruling (ledger 4); commit counts above two on several branches
(follow-ups, merges: squash at will); PR order and pairing (K-17 before K-29; K-50 before K-49;
Decimal K-50, octal-zero, K-49; Decimal K-17 and K-29 together); release_notes.adoc conflicts between
PRs; behavior-change notes for K-29 and K-49 PR texts; {fmt} path untested in upstream CI (libfmt
8.1/9.1/10.1, no fmt/base.h); not verified locally: MSVC older than 19.29, clang-cl, import std/CMake
module jobs, clang 5/6, GCC 15 module; clang4 leftovers ~/snr and three images.
- Close-out checks: every branch tip (16) is an ancestor of its `sn-remediation-all`, so the floor ran
  final code. Decimal middle PR state (K-50 + octal-zero, both from develop): headers auto-merge,
  `test/Jamfile` conflicts (both add lines at the same spot; union resolves it); with the union, the
  octal and both width-overflow tests pass on g++-16 and Apple clang at C++14 and C++20 (throwaway
  worktree, removed). Orchestrator doc commits int128-k49 9a8b7ca, int256-k49 115244a: quote the padded
  `c` results (`"A    "`) as the page does elsewhere (trailing spaces in a bare backtick span do not
  render as monospace). Docs not built (no Antora). The last K-49 commits (6decf1c, d59bc3f, 502d213d,
  9a8b7ca, 115244a) and the octal branch were checked by orchestrator diff, not by a reviewer pass;
  after them only B's host format tests and the floor ran (no MSVC CE, gcc:8+fmt or per-branch G3 rerun).

## 2026-12-21 Session 3 preflight

- safe_numbers `mythos_review` at 98ef0a72, working tree clean, `include/` and `test/` identical to
  `bf074d6`. Superproject b2 works (header staging no longer aborts), so G3 uses b2, not jam-suite:
  jam-plan.py cannot parse this Jamfile's `if` block, which swallows the whole `project` statement
  (every warning flag lost), and it treats `<library>/boost/charconv//boost_charconv` as header-only.
- G3 baseline: `./b2 libs/safe_numbers/test toolset={clang,gcc-16} cxxstd=20 -j8
  --build-dir=$WT/_b2/sn-base-{clang,gcc16}` (debug variant, pch on as in CI), logs
  `$WT/_runs/sn-base-{appleclang21,gcc16}-cxx20.b2log`; per-target results by the new
  `bin/b2-results.py LOG --expect PLAN` (plan from `jam-suite.sh --plan-only`; a planned target the
  log never mentions is `missing`, which is how b2 shows `<build>no`). Files
  `baseline/safe_numbers-98ef0a72-{appleclang21,gcc16}-cxx20-b2.txt`: Apple clang 419 pass, 8
  missing (the 8 GCC-only compile-assert entries); g++-16 427 pass. Compare with `jam-diff.py`.
  Dependency checkouts at the baseline: `baseline/safe_numbers-98ef0a72-deps.txt` (int128 `554`
  9a890da, charconv `develop` e869922, core `develop` 172dba2, random `overflow` 2bed229).
- Implementers never run b2 (shared `bin.v2`); they use `sn-cxx` or the compilers directly with the
  Jamfile warning set and `-Werror`. The orchestrator runs b2 with its own `--build-dir` and runs each
  wave's new targets through b2 right after wiring (pch force-include, `-O0 -fno-inline`).
- `gcc:16` is a local amd64 image (`docker run --pull never --platform linux/amd64 gcc:16 uname -m`
  gives x86_64, GCC 16.2.0), so K-39 has a G1 configuration.

## 2026-12-21 Session 3 Wave 1

- A (iostream): K-03/K-04/K-05 831f8197. B (utilities, numeric): K-20/K-21/K-37 92802a2f, K-08 f2cd178d.
  C (float_basis): K-24 690ce7e1, K-14 faac1e52, K-25 78f8dd3b. No existing test edited.
- G1/G2 green on g++-16 and Apple clang with the Jamfile warning sets; G4: K-24 host FIZ and x64
  (Rosetta honors MXCSR.DAZ: set/read back 0x1fc0, denorm_min/2*2 = 0), K-14 icpx red (-O0 precise
  segfault, -O2 strict underflow) then green, and red on the host once K-24 landed; K-25 i386 -O0
  red then green.
- Orchestrator wired 10 lines after the compile_assert block (K-14 comment reworded: red on any
  DAZ-only host once K-24 is in); b2 on the new targets, both toolsets, own build dirs: 10/10 pass,
  the two DAZ tests print "DAZ-only mode active" under b2 too.
- For G5: 8-bit basis bounded out-of-basis value throws domain_error while a wider basis sets failbit
  (A's lead); `volatile` in is_true_zero at run time (cost on fpclassify/isnormal callers); B kept T's
  operators on non-bounded paths and a raw path for bounded.

## 2026-12-21 Session 3 Wave 2

- Wave 1 G5 started (reviewer on 831f8197..f2cd178d + 52b458a5) in parallel with Wave 2 (disjoint files).
- A: K-19 e0a87363 (plan-named edits to the two bounded charconv tests: 6 + 8 asserts), K-06/K-22
  9e1ddeac. B: K-09 83d2b749, K-10 57be135c, K-35 89a8461d, K-36 30d9c8f1, K-34 1360cecc, K-12
  ead01657. C: K-13 0013d084, K-39 11b2f7f4, K-11 47bc0036.
- G4: K-12 green on host, ubuntu-x64, alpine-i386 (32-bit long; the old header returned wrong in-range
  values there) and s390x; K-09/K-35/K-36 i386 and s390x; K-39 gcc:16 amd64 c++26: red
  `raw_lanes was not declared`, green, and every simd test passes with the std::simd backend.
- K-35 has no host red: Core develop (172dba2) gained a `__SIZEOF_INT128__` byteswap branch after the
  review's a90a319. Red shown with `-U__SIZEOF_INT128__` (the MSVC path) and in alpine-i386. Accepted.
- Orchestrator wired 12 lines; b2 new targets on both toolsets: 12/12 pass; K-34 built at cxxstd-23;
  K-22 rejected on GCC by the overflow throw in constant evaluation of `operator""_u8`.
- Interim G3 at aba2b424 (before G5 follow-ups), fresh build dirs: 0 regressions on both toolsets,
  22 new entries pass (Apple clang 441 pass + 8 GCC-only missing; g++-16 449/449).
- Wave 1 G5 (reviewer, probes on frozen 52b458a5 and 98ef0a72): clean K-08, K-21, K-25 (i386
  red/green reproduced), K-14 code (add/sub UNREACHABLE unreachable on a 14x14 grid x 4 FP modes),
  K-03/K-05 sentry. Confirmed: (1) signed `next_multiple_of(MIN, -1)` (new: sat_i32 returns MIN+1
  silently, others throw; exact result MIN fits); (2) bounded extraction throws or sets failbit by
  basis width and magnitude (plan 2.3 says throw); (3) integer_utilities.adoc next_multiple_of text
  wrong for negative divisors and for products beyond the basis; (4) under DAZ `subnormal / 0` is NaN
  but classified divide_by_zero (verification.adoc:110/112 false). Concerns accepted: isnormal 2.4x
  slower on Clang through the volatile (redundant is_true_zero term), TU-wide GPU guard on the
  volatile, handler forms of div_ceil/next_multiple_of report one error up to three times.
- Follow-ups sent to the Wave 1 implementers: A bounded extraction always throws (saturation
  detection; 128-bit basis keeps failbit, documented); B MIN/-1, docs, single report for handler
  forms; C divide_by_zero needs an infinite result, isnormal term dropped, device-pass guard, docs.
- Wave 1 follow-ups: A 8095e15d (bounded extraction always throws domain_error: saturated limit
  detection; 128-bit basis keeps failbit, documented, not constructible before K-31), B c777b70b
  (next_multiple_of(MIN, -1) returns MIN; error inputs reported once, so handler forms change on the
  pre-existing unsigned path too: pass-through div_ceil(10, 0) gave 11, now 10; docs), C 2409e954
  (divide_by_zero needs an infinite result; DAZ subnormal / 0 is invalid_op) and 3387d61c (isnormal
  drops the redundant zero test: Clang loop vectorizes again, 2.15x; volatile skipped only on
  __CUDA_ARCH__/__SYCL_DEVICE_ONLY__ passes; DAZ fpclassify/ilogb change documented).
- Wave 2 G5: no correctness defect; K-09, K-10, K-11, K-12, K-13, K-19, K-35, K-36, K-39 clean.
  Confirmed: the raw literal operators (plan 2.3 wording) make the eight narrow literals parse at
  run time (`return 12345_u32;` calls the parser at -O2; loop 0.03 s -> 0.7 to 1.2 s). Orchestrator
  ruling (for Matt): numeric literal operator templates for `_u8`..`_u64`, `_i8`..`_i64` (CLUSTERS.md
  K-22 allows "raw or template"); `_u128`/`_i128` stay raw (tests call `operator""_u128("...")`).
  Concerns: K-34 line `<cxxstd>23` (msvc.jam has no 23, Clang 13 to 16 reject c++23) -> changed to
  `<cxxstd>latest` (b2 gives -std=c++26 on g++-16 and Apple clang 21; passes on both); K-19 HOST_DEVICE
  runtime `raw_value(Min)` -> hoist; stale K-22 comments.
- Compile-assert check (frozen HEAD, g++-16 -O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT): of the 22
  new tests only test_review_K-20 fails to build (constant zero divisor, "div_ceil divisor is zero"),
  as the existing test_unsigned_division does; CI enables compile_assert only for `quick` and expects
  `test_unsigned_division` to fail, so the suite is not meant to build under it (input for Session 5).
- Unowned pages (api_reference, reference, examples, design, overview, bounded_*): name lists only,
  no stale signature.
- Wave 2 follow-ups: A 7b6f8a9d (eight narrow literals as numeric literal operator templates: no
  parser call at -O2, loop back to 0.027 to 0.038 s, no compile-time change; `_u128`/`_i128` raw),
  819de5f5 (K-19 constexpr bounds), 64714f11 (literals.adoc wording). G5 part 2 clean (MSVC on CE with
  a structural copy: the C4702 pragma region is load-bearing).
- Float targets: K-14/K-24/K-25 pass or skip on alpine-i386 (default is SSE math there), s390x,
  ppc64le, arm32; g++ 9.4 is below the C++20 floor. K-25 fails under x87 math by hardware (drone
  ADDRMD 32 jobs: -m32, i686, FLT_EVAL_METHOD 2): fb80ca14 skip guard; MSVC x86 quiets a constexpr
  float sNaN when emitting it: 5e91837a builds the sNaNs at run time. MSVC x86 /Od reproduced K-25 at
  faac1e52, passes at HEAD (CE). All 22 new tests pass in the drone-like x87 configuration
  (`-march=i686 -mfpmath=387 -fexcess-precision=fast`, -O0/-O2). K-11 da39cc7a (exact threshold) was
  right only in round to nearest (G5 part 3: silent inf under FE_UPWARD); b4089774 classifies the
  narrowed result by its bits: correct in all four modes and under x87.
- G5 part 2/3 on Wave 1 follow-ups: e61b4bde fixes a CA false positive c777b70b introduced (an early
  divisor test let GCC fold `a / b` to a constant zero divisor in signed next_multiple_of; now divide
  first, then test); new CA guard compile_ca_div_ceil_runtime.cpp wired (80f34ea7). fdb05506: limit
  rule only without digit grouping (wrongly grouped text at the limit threw); MSVC STL stores the
  limits too (CE). Final rounds: no defects.
- Final G3 at b4089774 (fresh build dirs, regenerated plan): g++-16 450/450 (427 base + 23 new),
  Apple clang 441 pass + 9 GCC-only compile-assert entries not built; 0 regressions;
  `baseline/safe_numbers-b4089774-*-cxx20-b2-session3-final.txt`. Dependency checkouts unchanged
  since the baseline.

## 2026-12-21 Session 3 end

Closing checks after 3689fe4a: G5 part 4 on b4089774 and 64714f11 clean (four rounding modes on host
and in alpine-i386 x87 fast with -frounding-math; target bounds see the rounded value). Compile-assert
`compile_ca_div_ceil_runtime` compiles and `compile_fail_ca_div_ceil_zero` fails with "div_ceil divisor
is zero" at the b2 flags (-O3 -finline-functions) on gcc 11.5, 12.5 (x86-64), 13.3 (arm64), 14.2 (x86-64,
i386, i386 x87 fast). No stdout drift in any run target between the baseline and final b2 trees (both
toolsets, 35 examples included). Existing float tests (25, incl. streaming, rounding, charconv, simd)
pass under the drone-like x87 flags at -O0 and -O2. Dependency checkouts unchanged.

All 22 Session 3 clusters committed on `mythos_review` and reviewed (G5 to part 4); nothing pushed.
For Matt: (1) keep or revert 7b6f8a9d, the literal operator template ruling (plan 2.3 said
`const char*`); (2) behavior changes beyond 2.3: handler forms of div_ceil/next_multiple_of report an
error once (pre-existing unsigned path too), next_multiple_of(MIN, -1) returns MIN, bounded
extraction throws for any out-of-domain number but keeps failbit with a digit-grouping locale
(en_US.UTF-8 groups), K-11 finite-to-inf into a finite-bound target is overflow_error (was
domain_error), bounded NaN from from_chars is result_out_of_range, `_u64` no longer noexcept,
`1.5_u8` compiles to a run-time throw (compile error when constant-evaluated), DAZ fpclassify/ilogb
results, K-25 test skips under x87; (3) needs device CI: K-24 device guard, K-19 hoist, bit.hpp
byteswap paths; (4) K-34 Jamfile line uses `<cxxstd>latest`; (6) rulings to keep or revert: the
handler single report in div_ceil/next_multiple_of also fixed a pre-existing unsigned lead (shares
c777b70b/e61b4bde with the MIN/-1 fix, so not a clean revert); the K-39 `#error` for
SIGNED_SCALAR with std::simd (implementer asked, kept); the literal templates also break direct calls
such as `operator""_u8(5ULL)` (none in the repo) and change the exported module signatures;
(7) not verified locally: MSVC with the real headers beyond the K-25 CE build, Clang 13 to 16, a
release-variant or C++23 full suite, the std::simd backend after the float_basis/literals changes,
docs not built; (5) ledger leads (stale test comments
in test_literals.cpp and compile_fail_ca_div_ceil_zero.cpp, module GMF `<bit>`/`<locale>`).

## 2026-12-21 Matt's answers after Session 3 (recorded in remediation.md 2.1a)

1. Literal operator templates for the eight narrow suffixes: keep (7b6f8a9d).
2. Each behavior change follows the most correct option; a NaN parsed into a bounded_float does not
   follow the rest of the NaN handling: it reports `invalid_argument`. Floating or malformed tokens on
   the eight template suffixes are always a compile error. Bounded extraction should throw under a
   grouping locale too (64-bit temporary for 8/16/32-bit bases). Everything else kept as committed.
3. K-39 `#error`: keep.
4. K-34 Jamfile: standard by platform. Done in b4b48aca: `<cxxstd>23` with msvc and clang-13..16 not
   built, plus an MSVC-only `<cxxstd>latest` entry; verified on g++-16 and Apple clang (first entry
   cxxstd-23 passes, MSVC entry not built). If CI cannot handle it, remove the test from CI.
The three code follow-ups are Session 4 Wave 0 (remediation.md, Session 4).

## 2026-12-21 Session 4 Wave 0 (Session 3 follow-ups)

- New tools: `bin/sn-ov` (builds one TU with the implementer's own headers live and every other header
  from the frozen worktree `$WT/sn-frozen`, so parallel edits never mix), `bin/sn-g3.sh STEM BASE_GCC
  BASE_CLANG` (both b2 toolsets in parallel plus the compile-fail diagnostics, about 1.5 minutes),
  `bin/cf-diag.py` (error text of every compile-fail entry). `$WT/sn-frozen` was at 8a12c1a6.
- cf-diag at 8a12c1a6: all 73 compile-fail entries fail on both compilers and none only through the
  brace narrowing rule, so U-01 does not make one compile. `compile_fail_from_{be,le}_bytes_extent`
  fail because `u32` is undeclared (known lead).
- A: K-06 f73eb84b, a933e93c: floating and malformed tokens on the eight template suffixes are a
  static_assert. Seven run-time rows became seven compile-fail TUs (one construct each). No malformed
  non-floating token passes both lexers. Lead: `0o7_u8` (Clang extension) is a compile error on Clang.
- B: K-19 22ee348a: NaN into a bounded_float is invalid_argument. K-23 CONFIRMED on real cl.exe (19.51
  and 19.44, x64 and x86, /Od and /O2: 3 errors): the four `result = 0;` exits of the int64_t branch of
  `signed_intrin_mul`; there is no _mul128 there. Script `$WT/_tools/ce-msvc-safe-numbers.py`. Its early
  runs sent the comments of the K-23 test and min.cpp to Compiler Explorer (repo-relative review paths and
  the words "adversarial review"; no names or home paths); the script now blanks comments.
- C: K-03/K-04 255f56a1: bounded integers up to 64 bits are read through 64 bits. 255780-row grid before
  and after: no difference in the classic locale without exceptions(failbit), none for non-bounded or
  64-bit bounded types; under a grouping locale libstdc++ leaves a different unread remainder for
  overlong numbers (612 rows).
- G3 at 255f56a1 plus the K-06 Jamfile lines: g++-16 457 pass, Apple clang 448 pass (9 GCC-only and the
  MSVC-only K-34 entry not built), 0 regressions. `baseline/safe_numbers-255f56a1-*`.
- Agents' commits carry `Co-Authored-By: Claude Sonnet 5.6` (their own model).
- GCC 11 and 12 give a const type for `decltype` of a class NTTP (input for K-31).

- Wave 0 G5: no code defect. Follow-ups 03efb6d9 (K-04 rows for the failbit clear at the 64-bit limit,
  iostream.adoc) and 9234c8c2 (K-06 wording, `_i16` compile-fail). Extraction rule verified against a
  model on 11,016 cells per compiler; MSVC num_get stores the limit with failbit as the rule needs.
- Matt (during the session): (1) a number too large for the underlying float throws std::domain_error for a
  bounded_float too: 3267d295 (an infinite bound on that side, underflow and grouping locales keep failbit);
  (2) fix defects found along the way at once, one separate commit each.

## 2026-12-21 Session 4 Wave 1

- A: K-02 f3b11f81, K-33 5ebdede5. B: K-01 6f98dc9a f4954290, K-32 3d76ee80. C: U-01 inventory
  (`$WT/_notes/u01-inventory.md`, scripts `$WT/_tools/u01-inventory/`): no wired source breaks; four
  noexcept static_asserts and one overflow test need explicit basis arguments.
- Side fixes: 4ec21bc2 byteswap_impl for SYCL (develop's sycl-cmake-test was red on it), 9060bbd7 and
  de59e3d9 bounded_float construction, 8ed9bd8e vacuous noexcept rows of K-10 and K-20, aafe364f byte
  extent compile-fail tests, 77d56df6 signed literal compile-fail split, 75e2abdf and d431c33e stale test
  comments, 211b264b, a0b816e0, 4b4fb373 docs.
- Process: 5ebdede5 swept in the MSVC agent's uncommitted hunks of detail/simd/signed_ops.hpp (two agents in
  one file, orchestrator's mistake); they are split out by two follow-up commits, history is not rewritten.
- G5 part 1 (K-01, K-32): clean. Finding for U-01: class types and enumerations also reach the exact-basis
  constructor and truncate (reference_wrapper<uint32_t> to 65580 gives 44; vector<bool>::reference passes the
  bool ban). Orchestrator ruling: U-01 converts such an argument through the arithmetic type overload
  resolution picks, then range checks; bool, character and floating natural types are rejected.
- G3 at 5ebdede5 plus the Wave 1 Jamfile lines: g++-16 479 pass, Apple clang 470 pass, 0 regressions, 22 new
  entries; every compile-fail diagnostic compared, all changes intended. `baseline/safe_numbers-5ebdede5-*`.
- Wave 1 G5 part 2 (K-02, K-33 and the small commits): clean; 3,321 type pairs x 28 operators before and after,
  2.1M helper checks. Follow-ups: 1d4e592e (one diagnostic for rejected comparisons), int128 class types into a
  bounded_float (in 81ff6793), a77e382a (bounded_float text that underflows outside the domain throws on
  libc++ too).

## 2026-12-21 Session 4 Wave 2

- A: U-01 traits and scalar constructors 5b92fa09 d71a2bb0 1faa65a9, K-31 5292db38. B: U-01 bounded b69f946b,
  bounded_float 81ff6793. C: test preparation a32e758c, docs for K-02 and K-33, literal and byte order tests.
- MSVC (develop CI): 16ca1dbc C4723, 60eaa653 constant evaluation of the Win32 signed simd kernels (6d03273b
  takes the same hunks out of 5ebdede5 first).
- G3 at 5292db38 plus the Wave 2 Jamfile lines: g++-16 496 pass, Apple clang 487 pass, 0 regressions, 17 new
  entries. `baseline/safe_numbers-5292db38-*`.
- For CI: the little endian byte order functions are only proven by a big endian run (s390x container here).
- Wave 2 G5: 501 argument expressions x 35 targets x 10 forms, no wrong stored value in an integer or bounded
  target. Confirmed: enumeration arguments bound by reference (bit-fields, packed members, in-class static
  const): fixed 56c72567, 714532a2; the debugger printers and safe type bounds: fixed 6dd18f9d. f32 and f64
  took `({x})` through a conversion: fixed b1d3b250.

## 2026-12-21 Session 4 Wave 3

- A: K-38 fcb895ca, K-07 96a2a740, K-53 5631adb9, K-23 547b25a1 (red and green on real cl.exe), conversion
  messages c2d010a4, one diagnostic per rejected comparison b4c356a4 (bounded 33ce45c0, float 6096c3a7).
  C: docs for U-01 211b4792, K-31 7b43a060, K-07 3e3cce07 and page fixes.
- G5: K-07, K-38, K-23, K-53 clean (6.0M shift checks, 10.0M multiplication checks, cl.exe 368k).
- Orchestrator mistake, taken back: to restore `u32{j["count"]}` I had a class's conversion to exactly the
  target type used unchecked (33f78298, e89ba7c8). A json-like class then truncates before the check (300 into
  u8 and into bounded_uint<0, 100> gave 44). Removed by ee6cdcb5, 8dc1821b, 081a4ba6; the form is a compile
  error. The same look found that the natural type probe could prefer a narrower conversion function on
  const or ref qualifiers (since d71a2bb0): 6c3377bd rejects a class that offers a wider one.
- G3 run sn-s4w3 on Apple clang is void: float_basis.hpp was edited during the run and Clang rejects a stale
  precompiled header (195 false failures). Rerun sn-s4w3b at 6096c3a7: g++-16 503 pass, Apple clang 494 pass,
  0 regressions. Rule: no header edit while b2 runs.
- UBSan: 28 new or changed run tests, both compilers, clean (56c72567).
- Linux arm64, whole suite at -O1 (927f1e2c, runner `$WT/_runs/s4-linux/run.py`): g++ 13.3 493 of 493;
  clang++ 18.1.3 488 of 493. The five failures exist at 8a12c1a6 too: `__muloti4` link errors (fixed c8bba35d) and
  an LLVM AArch64 bug with signed zeros (ledger).
- Last changes: 6ce22282 (bounded_float rejects a class that offers a wider conversion), e92e6de7 (docs).
- Interim G3 at 6ce22282, not the end state, see the continuation below (sn-s4end, no header edited during the run): g++-16 504 pass, Apple clang 495 pass (the
  9 GCC-only compile-assert entries and the MSVC-only K-34 entry are not built), 0 regressions, no
  compile-fail entry compiles. `baseline/safe_numbers-6ce22282-*`. Dependency checkouts unchanged since the
  baseline (int128 9a890da, charconv e869922, core 172dba2, random 2bed229).

## 2026-12-21 Session 4 end (first close, superseded by the continuation below)

All ten Session 4 items (K-01, K-02, K-07, K-23, K-31, K-32, K-33, K-38, K-53, U-01) and the three Wave 0
follow-ups are committed on `mythos_review`; nothing was pushed. Frozen worktrees left under `$WT`:
sn-frozen, -w1, -w1r, -w2, -w3, -w3r, -final, -end (detached, `git worktree remove` when not needed).

For Matt, rulings to confirm (all committed): (1) U-01 covers enumerations and class types; a class with
several or a wider conversion does not compile (nlohmann::json: name the type); (2) `u8 a{{5}}` and
`u128{{hi, lo}}` no longer compile; (3) character bounds such as `bounded_int<'a', 'z'>` no longer compile
(K-02); (4) `shl<widen>` uses the bit width rule of `<<`; (5) sat_ and strict_ values compile as bounds, their
policy is ignored; (6) `requires { a == b; }` is true for rejected pairs of different width, policy or bounds;
(7) from_chars of a NaN into a bounded_float leaves ptr past the text.
Needs CI: msvc-14.5 x86 (C4723, not reproduced as CI saw it; `test_review_U-01_bounded_ctor_values` at x64
/O2), icpx on real hardware (SYCL runs), CUDA and SYCL paths of every new constructor, a big endian job for
the little endian byte order functions. Needs Visual Studio: NATVIS with safe type bounds. Known and open:
`test_simd_signed` crash on the windows-2025-vs2026 x86 runner.
Session 5 inputs: ledger leads marked K-30 and Session 5.

## 2026-12-21 Session 4 continuation: class arguments of U-01

The final review of 6ce22282 found more wrong values for class arguments, so the session was reopened.
- d6ff3399, 08bab8f3, 049c962e: the list of wider result types (6c3377bd, 6ce22282) is replaced by one rule on
  implicit conversions: however the object is passed, the conversion overload resolution picks must fit the
  natural type. b50ff3a7 adds the volatile forms: with all eight cv and value category forms every
  non-template conversion function is the best match for one of them.
- d17bf371, 7cbc8348: a class with a conversion to the target type itself, explicit or not (bounded types: also
  an implicit one to basis_type), keeps it. 2691568b: a class derived from a library type never takes the
  indirect route. 10d124ae: bounded_float sees a conversion to a class derived from its basis type (by the
  orchestrator; test row for MSVC bd610f11). Docs 5ed25314, 5f1051d4, 151f9806.
- Gate (reviewer, 2,735 arguments x 35 targets x 10 forms, two hosts, against 5ebdede5): no value that was right
  before U-01 is wrong now, except one ill-formed case GCC accepted by mistake (an explicit conversion to the
  target through two bases). Remaining wrong values are the accepted list below; the one row that was not on it is
  fixed by 10d124ae.
- Accepted by design: the only conversion the argument can use is an arithmetic one that truncates by itself
  (also when a wider one is explicit to another type, deleted, private, protected, ambiguous, or not callable on
  that object); a class with two bases of one template (u8 and u16) and its own operator int (pinned by a test);
  `struct D : u8 { operator u32() const; }` into u32 (K-33 constructor, same before U-01).
- Final G3 at 10d124ae (sn-s4end5, no header edited): g++-16 504 pass, Apple clang 495 pass, 0 regressions, no
  compile-fail entry compiles. `baseline/safe_numbers-10d124ae-*`. bd610f11 changes one test row after it (run on
  both hosts and MSVC). G4 at 10d124ae: K-02, K-23, K-33 and U-01 tests on gcc:11, alpine-i386 and ubuntu-x390x
  pass. UBSan: every U-01 run test clean at 7cbc8348 (implementer).

For Matt, in addition to the list above: (8) a class that converts implicitly to several arithmetic types does not
compile (nlohmann::json); (9) private inheritance from a safe type plus `operator int` does not compile, as before
U-01; (10) `std::vector<u8>(v16.begin(), v16.end())` compiles now, range checked (K-33); (11) `x.basis_ = ...`
bypasses the checks since K-31; (12) K-53 uses one literal per width instead of `div_by_zero_msg`; (13) an infinite
bound of a bounded_float keeps failbit on overflow. The subject of aafe364f is wrong (it is about the byte
extent tests); agents' commits carry a Sonnet trailer. The docs were rendered with Asciidoctor, not built with Antora.

## 2026-12-22 Session 5 preflight

- HEAD fb75011c, tree clean. `sn-g3.sh sn-s5pre` against the Session 4 final baselines: 0 regressions, g++-16 504 pass,
  Apple clang 495 pass, no compile-fail entry compiles. Dependency checkouts unchanged since the baseline.
- New tool `bin/ca-sweep.py`: builds every test and example with the compile-assert feature on (b2 builds only a dozen
  that way), so a CONST_P change that fires on run-time operands shows. Base at fb75011c in
  `baseline/safe_numbers-fb75011c-ca-sweep-*`: g++-16 228 ok, 48 stopped by the feature; Apple clang 228 ok, 7 stopped,
  41 with a surviving undefined symbol (K-26); 72 need SYCL or CUDA. Frozen worktree `$WT/sn-frozen-s5`.
- Red at HEAD: K-26 and K-41 (Apple clang builds them), K-30 (both), K-40 and K-47 (g++-16 builds them), K-42 and K-43
  (both stop them), K-46 (g++-16 with ASan stops it). K-48 needs GCC 11 to 13 (g++-16 rejects it already).
- Upstream moved since Session 1: charconv develop c63ce6a (was e869922), decimal develop 68a883a0 (was a9b0e77c). The
  other four are unchanged and none of the 23 branches is on a remote. Nothing rebased (owner action before the PRs).

## 2026-12-22 Session 5 Wave 1 and Wave 2

Compile-time checks (K-26, K-40 to K-43, K-46 to K-48):
- 2c7a350b guarded the checks on the raw operands and failed G5: GCC 12, 13 and 16, i386 GCC and Clang 16 and 19 stopped
  valid constant operations, because operands can be constant while the overflow flag is not folded yet. Rule since
  fb34c6ab: a check fires only when the operands and the condition are both constant, so a missed fold is a missed report
  and never a false one. Forced inlining from the operators to the checks, only while the feature is active, finds those
  reports again and is the K-47 fix.
- Fire and miss matrix (`$WT/_tools/s5-ca-matrix`, 2582 cells): 0 unintended verdicts on g++-16, Apple Clang 21 and
  Clang 23 at -O2 and -O3 (112 to 208 before). Two at most on GCC 11, 12, 13.3 and i386: bounded `div_ceil` and
  `next_multiple_of` with a zero divisor, and one i386 u128 shift; the old headers missed them too.
- Side fixes, one commit each: a9db365f (MSVC defined the ACTIVE macro with the feature off), 78c6fa26, f09b02fa, d794fac9
  (NEVER_NULL and scalar macros), f76d8fb2 (HWASan), 89446367 (`div_ceil` on handler types), ea4faaf8 (a Clang -Wall
  warning in the shift check, found by b2). The -Wall scan of all 359 tests and examples shows no warning that only the
  feature adds.
- Sweep, start against end: g++-16 48 to 58 stopped (new tests and one handler test); Apple Clang 7 stopped and 41 link
  errors to 59 stopped and none.

K-30 (c98ddb1b): 240 throws in constant-evaluated branches go through one macro. `-E -P` with exceptions on is identical
(host, module define, CUDA stubs, SYCL passes). K-53 text checked again: same file and line, message still quoted.

Module (adf20d63, 57cad283, 9673970d): the global module fragment stages every header, and about 65 public names are
exported that were not. Clang 23 and GCC 16 build the module and run `quick_test.cpp` at C++20 and C++23; with Clang 23,
116 tests build through `import` (41 before; the others use `detail` names or need the test's own includes).

Tests: 0db7fd23, e0d8ac98 (guards in the upstream-dependent tests). 7bfcce33: the K-11 and U-01 class argument tests did
not build with Clang below 18; found by the first complete run of the suite with Clang 13.

Gates at 7bfcce33 or earlier with identical headers (ea4faaf8):
- G3 host, C++20 and C++23: 0 regressions, g++-16 521 pass, Apple Clang 505 pass, no compile-fail entry compiles.
- Apple Clang with ASan and UBSan, whole suite: 499 pass, 0 fail.
- Ubuntu 22.04 arm64 with a real b2 set up as drone does (`$WT/_tools/s5-b2-floor.sh`): GCC 11 521 pass, 0 fail;
  Clang 13 494 pass and the two tests above, green since 7bfcce33. New tests in release: Clang 13, 14, GCC 11, 12 green.
  GCC 13.3 with ASan and UBSan: new tests green.
- CI toggle check: `quick` builds and `test_unsigned_division` fails with the feature on.
- G4 from the plan: K-48 on GCC 13.3 arm64, K-39 on `gcc:16` amd64 at C++26 (-O0 and -O2, 45 of 45), K-14 with icpx 2026.1.
- Findings table (`bin/findings-table.py`, `baseline/safe_numbers-25b2bf97-findings.txt`), 83 findings: every fixed cluster
  is green, except part C (-Og) of K-47 L11-F4-02 on GCC, a documented limit since 5fd21d6d. Red as expected: upstream K-15 to K-18, K-27 to K-29, K-49 to K-52; documented K-44, K-45,
  K-54. Red by a decision of an earlier session: K-07 L04-F2-03 (`shl<widen>` with a count of 200 throws), K-11 L06-F3-04
  rows 1 to 3 (not upheld by the validator). Red without a cluster: 14 findings behind the open questions
  of REPORT.md 3.2 and L04-F2-02 (rated uninteresting). The L02-F1-04 script stops at
  its setup check since U-01: `u64{-1}` and `u128{-1}` now throw at run time and are errors in constant evaluation, and
  floating point arguments are deleted, so its question is answered.

G5 round 2 (2c7a350b..f333d21a): K-26, K-30, K-40 to K-43, K-46, K-48 and the exports clean. Found and fixed:
- 5fd21d6d: forcing the operators and named functions inline made GCC reject correct code (run-time operands in a function
  with `optimize("O0")`; the address of `div_ceil` or `next_multiple_of` at -O1). On GCC only internal helpers are forced
  now. The overflow conditions are plain arithmetic on the operands, because GCC 11 to 13 fold the overflow builtins too
  late once the operators are ordinary functions. Test `compile_review_K-47_ca_callers.cpp`: 19 errors before, none now.
  Cost on GCC: fewer reports at -Os and none at -Og (both as before the session; forced inlining at -Og also rejected a
  correct `a > b ? a - b : b - a`), and some missed 128-bit ones in files with hundreds of them.
- 2eacb4ae: i128 sums and differences are decided on 64-bit words, and products too where the compiler has no `__int128`
  (GCC 11, 12 and i386 had lost reports). The three conditions agree with `__int128` in 440 million checks (147 million
  pairs; the commit message says pairs by mistake): every 8-bit
  pair, and powers of two with neighbors plus random values at 16 to 128 bits, both compilers, -O1 to -O3, UBSan.
  A first form of the product was miscompiled by GCC 16.2 (`leads/gcc16_vrp_miscompile.cpp`); the library avoids it.
- 589162e6: the inactive expression macros put their operand in parentheses; a GCC 12 warning in NEVER_NULL.
- 9673970d: the module fragment lacked `<boost/int128/charconv.hpp>`, which stopped GCC 16.
- The clang-win CI job is excluded from the K-30 and valid-constants lines.

## 2026-12-22 Session 5 G5 round 3 (final integration review) and close

Review of `bf074d6..25b2bf97`: no correct program breaks on GCC, no wrong answer of the helpers in 1.0 billion pairs, no
new warning. Fixed, one commit each:
- c755dfd1 (K-30): without exceptions, Clang 14 with `-std=c++2b` and libstdc++ 12 returned the wrapped value of a
  violation. The branch now calls `std::abort`.
- 28cb8ed9 (K-40): Clang at -O2 did not report constant `i128` sums and differences in function objects.
- 7a945089 (K-40): GCC 11 at -O2 did not report `u128` operations on `int` literals.
- 265fa956: the checks are inactive in CUDA and SYCL device code and in the GCC module, none of which could build them
  (SYCL, GCC module) or only with 94 more warnings (nvcc).
- 0bda44c7, 2a93a62b, 3c758fcc: a wrong sentence and two limits on the docs page, a stale test comment, `cf-diag.py`.
- 61b1195d, found by the gates of the commits above: the cause of the first item. `std::is_constant_evaluated()` is true at
  run time there (LLVM 55638), so violations also threw without a location and most compile-time checks were skipped. All
  114 uses go through `detail::is_constant_evaluated()`, which uses the builtin. New run test: 41 failures before, 0 now.
  Correction: the K-26 test was red in that configuration since 630e4339. Wave 1 and 2 had run Clang 14 at C++20 only,
  and Drone runs `2b` as well.

Left as recorded in ledger section 5: the `detail` basis types over `unsigned __int128`, some constant `i128` products on
Clang, duplicate traits, the Clang `target` attribute limit.

Gates on the headers of 61b1195d:
- G3 host, C++20 and C++23: 0 regressions, g++-16 526 pass, Apple Clang 510 pass, no compile-fail entry compiles, same
  diagnostics as before. The 4 and 20 entries that do not pass are excluded by design. Baselines `safe_numbers-61b1195d-*`.
- Whole suite, Clang 14 `-std=c++2b`, release, Ubuntu 22.04 arm64: 509 pass, 0 fail. New tests, debug and release: Clang 13
  and 14 (C++20 and 2b), GCC 11 and 12 all pass.
- Compile-assert tests on i386 GCC 14, s390x GCC 13 and Clang 15 to 17: all as expected.
- Module: Clang 23 and GCC 16 build it and run `quick_test.cpp`, feature off and on. nvcc 12.8 and icpx: feature on builds,
  a host violation is still reported, no added warning.
- Violation files against the session start: no report lost on Apple Clang and g++-16 at -O2. The first run of this
  comparison checked no file on the host (BSD `xargs -I` limit); the script now fails when a file is missing.

Session 5 close. All 55 rows of ledger section 3 are `committed`. Session 5 was the last one of the plan. For Matt:
1. Nothing is pushed: `mythos_review` (origin has an older state of it) and the upstream `sn-*` branches need a push and
   PRs. Charconv develop moved to c63ce6a and Decimal develop to 68a883a0, so recheck or rebase those branches first.
2. Uncomment a line in `test/Jamfile` when its upstream fix is in develop: K-15 to K-18, K-27 to K-29, K-49 to K-52 (11
   lines; K-51 needs 2 GiB, so it is opt-in).
3. Only CI can check: MSVC (x86 C4723 is still open on develop), clang-win, Cygwin, CUDA and SYCL runs on a device.
4. The 15 open questions of REPORT.md 3.2.
5. Report the GCC 16.2 miscompile (`leads/gcc16_vrp_miscompile.cpp`) or not.
6. The tests in `modules/Jamfile` include the headers and never import the module; only `quick_test.cpp` checks it.

Added after the close:
- More gates on 61b1195d, all clean: fire and miss matrix at -O2 on g++-16, Apple Clang 21 and Clang 23 (0 unintended of
  2582 each); compile-assert tests on Clang 19 and 22 and x86-64 GCC 14; valid callers on those hosts, GCC 11, 12 and
  Clang 14 (C++20 and 2b); violation files on Clang 14 and GCC 11 at -O2 (nothing lost against 25b2bf97; against the session
  start the 14 `i128` products of ledger section 5).
- Not reviewed: the eight commits c755dfd1 to 61b1195d answer G5 round 3 and were gated, but no reviewer has read them. The
  "G5" of ledger rows K-26, K-30 and K-40 covers their commits up to 2eacb4ae.
- Not run on 61b1195d: the matrix at -O3 and on GCC 11, 12 and 13.3, and the documentation examples (all passed on the same
  headers without the last commit); the ASan and UBSan suite (last run before round 3); the violation files at -O3 and on
  Clang 23; any MSVC build. `detail::is_constant_evaluated()` calls `__builtin_is_constant_evaluated()` on every compiler,
  MSVC included, so the first MSVC CI run is the check of that.
- The `safe_numbers-61b1195d-*` baselines name 3c758fcc with a dirty tree: they were taken just before the commit, with the
  same headers and tests.
- Commit messages: 2eacb4ae says pairs where it means checks; some agent commits carry a Sonnet trailer. The session did
  not run at the effort the plan names (xhigh). The owner lists of the Session 1 to 4 closes still stand.
- `$WT` holds about 49 GB of worktrees, overlays and run logs; nothing there was removed.

## 2026-12-23 Landing session

Review of c755dfd1 to 61b1195d (`snfix-review`): no wrong value, no lost run-time violation, no correct program newly
rejected. Two CI failures found, reproduced here and fixed; the reviewer then read the fixes and found nothing blocking.
- 24646a40 (K-40): 7a945089 always inlined the conversion helpers, and GCC 11 to 14 for i686 then missed u128 divisions by a
  literal zero and `u128{1} - u128{2}` at -O1 and -O2. Forced inline only with `__int128` now. The Alpine i386 gate did not
  show it because its GCC targets i586. New test `compile_fail_review_K-40_ca_u128_literal_div.cpp`.
- a537390c (K-30): `test_review_K-30_no_exceptions_stops.cpp` leaks through `longjmp`, so ASan on Linux failed it. Not built
  there now. macOS has no leak check, which is why the Apple Clang run was green.
- bee2b743: the docs page names what can go unreported. d1e576c6: `jam-plan.py` reads features declared in `build.jam`.

Checks that Session 5 had skipped. Run on 61b1195d; the header change of 24646a40 leaves the preprocessed 64-bit code the
same on g++-16 and Apple Clang, feature on and off, so the 64-bit results hold for the tip:
- Fire and miss matrix at -O3, 2582 cells each: g++-16, Apple Clang 21, Clang 23: 0 unintended. GCC 13.3: 2, GCC 12: 8,
  GCC 11: 10, all missed reports and the same cells as the last Session 5 run. Correction: the Session 5 entries say "two at
  most" and "all passed"; 2eacb4ae and later left six constant `i128` products unreported on GCC 11 and 12.
- ASan and UBSan, whole suite, Apple Clang: 503 pass, 0 fail. At the tip also ASan with leak checks on Ubuntu 22.04 arm64, GCC 11,
  real b2: 505 pass, 0 fail. Run that one for every new run test, since macOS has no leak check.
- Violation files at -O3 and on Clang 23 against the session start: many gained; lost only products of two division results
  (`u128` on Apple Clang at -O3, `i128` and `u128` on Clang 23). Ledger section 5 now names the `u128` ones as well.
- Documentation examples, on 61b1195d and again at the tip: the same 405 lines, as the page says; the 8
  differences are the 32-bit operations it lists.
- MSVC (Compiler Explorer): `quick` and `test_review_K-30_runtime_is_not_constant` with 19.51 at /W4 /WX, x64 and x86; the
  latter also with 19.44 and /std:c++latest; one SIMD and three U-01 tests: all pass.
  `test_review_U-01_bounded_ctor_values` is too large for that service on x64 (the old headers fail there too).
- Not on the list but touched by 61b1195d: the std::simd backend (GCC 16 x86-64, C++26, 22 files at -O0 and -O2) and the
  scalar SIMD kernels (12 runs): all pass.
- G3 at 24646a40 and a537390c, C++20: g++-16 527 pass, Apple Clang 510 pass, 0 regressions. `safe_numbers-24646a40-*`.
- 32 bit: the compile-assert tests on i686 GCC 11 to 16, 88 checks each, as expected (GCC 14 and later report the `literal` test at
  -O3 only, so it is not built for 32 bit). Tools and image files: `$WT/_tools/landing`.

Upstream branches. Correction to the Session 5 close: Matt had pushed `sn-remediation-all` of Int128, Int256 and Decimal on
2026-12-22 and opened int128 558, int256 12 and decimal 1606 from it; Core `rotl-int-min` is on his fork without a PR.
- The three PR branches got new commits on top, so a plain push fast-forwards. Develop is merged into Int128 and Decimal;
  Int256 lacks only the bot commit of the amalgamated header. Fixed: the `-fno-exceptions` jobs (unused parameter in
  `format.hpp`, and tests with `try`; also checked with {fmt} 12 on the host), MSVC C4459 in the Int128 rotate test, the
  WebAssembly jobs (exceptions were off), and the empty heading in the Int256 release notes that the bot reported.
- Host suites on current develop against the branches, two compilers and two standards each: 0 regressions in Int128, Int256,
  Decimal and Charconv. WebAssembly suites at C++20 pass (Int128 `check_cmake_version` fails only in this 1.92 checkout).
- CI floor (10 configurations at -O3): Charconv and Int128 0 fail, 0 regressions. Not run for Int256 and Decimal.
- Charconv: six branches rebased on c63ce6a, same patches; every defect is still on develop. Hashes in the ledger. The old
  integration branch is kept as `sn-remediation-all-e869922`.
- Core and Random develop have not moved: nothing to update.

For Matt:
1. Push: `mythos_review`, the three `sn-remediation-all` branches, the six Charconv branches, Random `sn-k18-...`.
2. Charconv PR 327 by an outside contributor fixes the K-16 defect differently and conflicts with our branch.
3. Int256 CI hits its 180 minute limit on develop too (ledger section 5), so PR 12 can stay red after the fixes.
4. The Int256 release notes list the stream fixes under "Unreleased" and the format features under "v1.0.0".
5. Decimal PR 1606: most Drone stages failed at `clone`, before any build. They need a new run.
6. Without exceptions the four format tests are skipped as a whole, so valid specifications are only compiled there.
7. Still open from Session 5: the commented Jamfile lines (after the upstream merges), clang-win, Cygwin and device runs,
   REPORT.md 3.2, and the GCC 16.2 miscompile.

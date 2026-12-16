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

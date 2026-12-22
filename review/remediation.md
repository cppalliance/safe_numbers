# Boost.SafeNumbers review remediation plan

Paths used below: `BOOST` = `/Users/mattborland/Documents/boost`, `SN` = `BOOST/libs/safe_numbers`,
`R/` = `SN/review/regressions/`, `V/` = `SN/review/verdicts/`, `inc/` = `SN/include/boost/safe_numbers/`,
`WT` = `/Users/mattborland/Documents/sn-remediation` (parent of every upstream worktree).

## 1. Context

The adversarial review of Boost.SafeNumbers (`SN/review/REPORT.md`, 2026-12-14) confirmed 64
findings that reduce to 54 defects (clusters K-01 to K-54), plus one unvalidated item (U-01) that
Matt asked to include. 12 clusters sit in other libraries: Charconv (6), Int128 (4, plus K-09),
Random (1) and Core (K-09). `R/` holds one regression test per cluster and `JAMFILE_SNIPPET.txt`.
Nothing has been fixed: the library headers and tests are byte-identical to the review baseline
`bf074d6` (only docs moved).

Goal: fix every cluster, land its regression test in the owning library's suite, and prove each
fix red before and green after. safe_numbers work goes on the current branch (`mythos_review`).
Every other library gets one worktree and one branch per fixed issue, holding the reproducer and
the fix for that issue only.

The authoritative description of each defect (root cause, affected inputs, fix location) is the
cluster's entry in `SN/review/triage/CLUSTERS.md`. The minimal reproducer is `V/<finding>/min.cpp`.
This plan does not restate them. Line numbers in CLUSTERS.md are valid only until the first edit
of a file, so locate sites by symbol.

## 2. Scope and decisions

### 2.1 Decided by Matt (2026-12-15)

| Topic | Decision |
|---|---|
| Commits | Agents commit locally and never push. safe_numbers: one commit per cluster, made by the implementer that owns the files (section 5.4). Upstream: two commits per branch, reproducer first, fix second. |
| Mirrors | Int256 twins, a Boost.Core branch for rotl/rotr, and Decimal's vendored int128 copy all get per-issue branches. |
| K-44, K-45, K-54 | Docs fix only. Their tests are not wired into the Jamfile and stay in `R/` as documented limits. K-26, K-43, K-46, K-47, K-48 get mechanism fixes with live tests. |
| U-01 | In scope for bounded and scalar types, as a checking constructor (section 2.3). This reverses the Q-04 answer. |

### 2.1a Decided by Matt (2026-12-21, after Session 3)

| Topic | Decision |
|---|---|
| Literal operators (K-06, K-22) | Keep the numeric literal operator templates (`template <char...>`) for `_u8`..`_u64`, `_i8`..`_i64` (7b6f8a9d). This replaces the `const char*` wording of 2.3 for those eight; `_u128`/`_i128` stay raw. Accepted: direct calls such as `operator""_u8(5ULL)` no longer compile, exported module signatures change. |
| Floating or malformed literal tokens | Always a compile error on the eight template suffixes (static_assert in the operator), as before K-06 when `1.5_u8` was ill-formed. Overflow keeps the run-time `std::overflow_error` (existing tests pin it; compile error when constant-evaluated). `_u128`/`_i128` keep the run-time `std::invalid_argument`. |
| Behavior changes from Session 3 | Each follows the most correct option. Kept as committed: handler forms of `div_ceil`/`next_multiple_of` report an error once (also on the pre-existing unsigned path); `next_multiple_of(MIN, -1)` returns MIN; K-11 finite-to-infinite narrowing is `std::overflow_error`; `_u64` is not `noexcept`; DAZ `fpclassify`/`ilogb` results; K-25 test skips under x87 math. |
| NaN into a bounded float (K-19) | `from_chars` of a NaN into a `bounded_float` reports `std::errc::invalid_argument` (not `result_out_of_range`), target unchanged, no throw. It does not follow the rest of the NaN handling. |
| Bounded extraction (K-03, K-04) | Most correct option: a bounded target throws `std::domain_error` for any out-of-domain number, also under a digit-grouping locale. Read 8, 16 and 32-bit bases through a 64-bit temporary so the saturated-limit rule is not needed there; the grouping ambiguity may remain only at the 64-bit limit (and for 128-bit bases), documented. |
| Bounded float extraction (K-04), decided during Session 4 | A number too large for the underlying `float` or `double` (`1e39` into `bounded_float<0.0F, 100.0F>`) throws `std::domain_error` like any other out-of-domain number, instead of setting failbit. |
| Defects found along the way (2026-12-21) | Fix them as they are found, one separate commit each, and report them afterwards. This replaces "leads are recorded, not fixed" of sections 2.2 and 4 for safe_numbers. Upstream libraries still get leads or their own branches; nothing is pushed. |
| U-01 and class types (orchestrator ruling, Session 4, to confirm) | Enumerations and classes with one implicit integer conversion are converted once and range checked. A class with several, or with a wider conversion, does not compile, because it can truncate before the check. The exact-basis constructor takes only the exact type, so nested braces (`u8 a{{5}}`) do not compile. |
| K-39 `#error` | Keep the `#error` for `BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR` with the std::simd backend. |
| K-34 Jamfile | Set the standard by platform: `<cxxstd>23` with Clang 13 to 16 not built (they reject `-std=c++23`), and a second MSVC-only entry at `<cxxstd>latest` (msvc.jam has no 23). Done in b4b48aca; if CI cannot handle it, remove the test from CI. |

### 2.2 In scope

- 54 clusters and U-01: 44 items in safe_numbers, 11 purely upstream, K-09 in both.
- Upstream branches: Charconv 6, Random 1, Core 1, Int128 5, Int256 5, Decimal 5 (23 in total).

Out of scope (record leads in the ledger, do not fix): the 15 spec questions of REPORT 3.2, the
doc discrepancies D-02 to D-32 of REPORT 3.4 except where a cluster's own fix changes that text,
the unfiled leads of REPORT 4.4, module/CUDA/SYCL coverage gaps, and Q-19 (bounded policies).

### 2.3 Design defaults for points the review left open

These are the planner's defaults. Approving the plan approves them. An implementer who finds one
unworkable stops and reports; nobody picks a different design silently.

| Item | Default |
|---|---|
| K-02 | Replace `std::is_signed_v`/`std::is_unsigned_v` in the two traits with an allowlist: the standard signed and unsigned integer types (no `bool`, no character types) plus the int128 types. `_BitInt` and floating targets stop compiling; the dead float range branch goes away. |
| K-03 to K-05 | Assign the target only when `!is.fail()`. An 8-bit value out of range sets failbit and leaves the target unmodified. Whitespace is skipped (honoring `skipws`) before the minus peek, which still throws `std::domain_error`. A bounded target out of domain throws `std::domain_error`; invalid text sets failbit and never throws. |
| K-06, K-22 | All integer literals become raw literal operators (`const char*`) over one shared constexpr token parser in `literals.hpp`. Hex, binary, octal and digit separators give the language value. Floating forms throw `std::invalid_argument`. Out of range throws `std::overflow_error` (a compile error when constant-evaluated). `compile_fail_*_literals.cpp` must still fail. |
| K-07 | `shl<widen>` returns the next wider type (as `widening_mul` does) by delegating to the wider default type's checked `<<`, so the Q-01 formula and `std::overflow_error` apply in the wide type. `u128` is rejected with a `static_assert`. No named `widening_shl`. |
| K-08 | `gcd`/`lcm` work on unsigned magnitudes. A result that does not fit `T`, and an `lcm` product that overflows, throw `std::overflow_error` on every policy form. `noexcept` is dropped. |
| K-10 | Bounded `bit_ceil`/`bit_floor`: a power of two that does not fit the underlying type throws `std::overflow_error`; a result outside `[Min, Max]` throws the bounded constructor's `std::domain_error`. `noexcept` is dropped for bounded arguments only. |
| K-11 | Finite to infinite narrowing throws `std::overflow_error`, as `operator OtherBasis` already does. |
| K-12 | Out of range throws through the existing `throw_cmath_domain` (`std::domain_error`), the same path as NaN and infinity. The range test is exact and done in the float domain. |
| K-19 | Q-06 as read: the value is unmodified on any failure, including float `result_out_of_range`; a bounded target never throws and reports `result_out_of_range`. `test/test_unsigned_bounded_charconv.cpp` and `test/test_signed_bounded_charconv.cpp` assert today's throw and change with the fix. |
| K-09 (safe side) | `inc/bit.hpp` reduces the count modulo the width in unsigned arithmetic before calling Core or Int128, so safe_numbers is correct whatever the upstream state. |
| K-31 | `basis_` becomes a public data member of both integer basis classes (the only way to make them structural). The docs say it is not API. Only what the test needs; policy forms as bounds stay unsettled. |
| K-33 | An `explicit` converting constructor template from another safe integer type with the same policy, either signedness. Value-preserving directions are unchecked; the others range check and throw `std::domain_error` on every policy (conversions always throw). It must not make mixed-type arithmetic or comparison compile. |
| U-01 | Scalar types: an `explicit` constructor template for builtin integer types other than the basis type (the K-02 allowlist) that range checks and throws `std::domain_error`. Every other arithmetic argument that is not the basis type (floating types, character types) is deleted, so nothing reaches the exact-basis constructor through an implicit conversion; `bool` stays rejected. The exact-basis constructor stays `noexcept`. Bounded types: the same template, checking the wide value against `[Min, Max]` before any narrowing. Known cost, accepted: brace initialization from a non-basis value was ill-formed by the narrowing rule and becomes a checked conversion (still a compile error when constant-evaluated). |
| K-23 | Pass the low 64 bits of the product as the handler fallback. Validated by the forced-branch method of `V/L05-F1-01/min.cpp` and in the i386 container; ledger says "needs MSVC CI confirmation". |
| K-26 | Add `nothrow` to the failure function declaration so Clang emits a call, not an invoke, inside `try` blocks and reports at compile time. If that does not make the test fail to compile on Apple Clang 21 and Clang 23, fall back to a docs fix and leave the test unwired. |
| K-46 | Compile-assert expands to nothing when AddressSanitizer is active (`__SANITIZE_ADDRESS__`, `__has_feature(address_sanitizer)`), and the docs say so. |
| K-47 | Force-inline the operator helpers when the macro is on. Same fallback rule as K-26. |
| K-30 | With exceptions disabled, constant-evaluated branches call a non-constexpr function through one macro in `inc/detail/throw_exception.hpp`; with exceptions enabled the expansion is the same `throw` as today. |
| K-34 | Keep `has_denorm`/`has_denorm_loss` in every standard mode and silence the deprecation warning locally. |
| Stacked branches | Two upstream fixes that edit the same function are stacked: K-27 on K-15 (Charconv), K-29 on K-17 and K-49 on K-50 (Int128, Int256, Decimal). Every other branch starts at `origin/develop`. |
| Upstream-dependent tests in safe_numbers | The 11 safe_numbers tests that need an upstream fix (K-15, K-16, K-17, K-18, K-27, K-28, K-29, K-49, K-50, K-51, K-52) are copied to `SN/test/` and listed in the Jamfile commented out, under a heading that names the upstream branch to wait for. |

## 3. Ensemble

| Role | Who | Notes |
|---|---|---|
| Orchestrator | The main session: Opus, effort xhigh, started in `BOOST` | Coordinates, creates worktrees, records baselines, owns `SN/test/Jamfile` and the ledger, runs the session gates. Does not write fixes. |
| Implementer x3 | `snfix-impl` (Sonnet, effort high), three instances per wave | Each owns a disjoint file set or worktree for the wave. |
| Reviewer | `snfix-review` (Opus, effort xhigh, no Write/Edit) | Reviews each wave's diff, returns findings as text. |

Do not use the `sn-*` agents or `/sn-review`: they carry read-only hooks and the review tripwire,
which trips by design once fixes start.

Before each session (Matt):

1. Start Claude Code in `BOOST` (not in `SN`): the project CLAUDE.md and the memory notes load
   from there, and the agent files are user level so they load from any directory.
2. `/model opus` at effort xhigh. The saved default for new sessions is currently Fable.
3. `mkdir -p /Users/mattborland/Documents/sn-remediation`, then `/add-dir` that directory, and use
   a permission mode that lets subagents edit and run compilers, git and docker there without
   prompts. Background subagents cannot answer a permission prompt.
4. `advisorModel: fable` is set in `~/.claude/settings.json`, so every subagent inherits the
   advisor (the review measured the cost). Run `/advisor` to turn it off if that is not wanted.

## 4. Ground rules for every agent

- Follow `BOOST/CLAUDE.md` exactly: ASCII only, no dashes as prose punctuation, braced
  initialization, `auto`, Allman braces, snake_case, short comments, and the language floor of
  each library (`cxx_std` in its CMakeLists: Charconv, Random 11; Int128, Int256, Decimal 14;
  safe_numbers 20; Core keeps its own `BOOST_CXX14_CONSTEXPR` style).
- A regression test is the acceptance spec. Never weaken or delete an assertion to make it pass.
  Where a test accepts any `std::exception` because the type was unsettled, tighten it to the
  type in section 2.3.
- Existing tests may change only where this plan names them (K-19) or where a section 2.3
  decision changes documented behavior (U-01, K-20 `noexcept`, literals). Every such edit is
  listed in the ledger and shown to the reviewer.
- Do not assume a failure is pre-existing. Compare against the recorded baseline.
- Never push. Never touch: the in-flight checkouts in `BOOST/libs` (charconv `overflow`, random
  `overflow`, int128 `554`, int256 `vector`, core `develop`, decimal `develop`), the `avr`
  worktrees, any `extra/single_include/` file (CI regenerates them), the multiprecision
  submodule, and `SN/review/` outside `review/remediation/`.
- No new top-level namespace outside `boost::`. Helpers go in the library's detail namespace.
- Leads met along the way (REPORT 4.4 and anything new) are recorded in the ledger, not fixed.
- Scratch files go to the session scratchpad or `$TMPDIR`, never into a repo.
- Shell: use absolute paths and `git -C <repo>` instead of a leading `cd`. The Bash tool runs zsh:
  unquoted variables do not word-split and bare tool names can vanish inside `$(...)`, so use
  absolute tool paths there; do not gate on the exit status of `cmd 2>/dev/null`.
- The CMake test job reads only three-token Jamfile lines (`run x.cpp ;`) and ignores every line
  that carries requirements. A test that needs a define, a standard or a flag must carry it on
  its Jamfile line (it is then b2 only); never wire such a test as a bare line.

## 5. Workspace

### 5.1 Ledger (the resume point between sessions)

The orchestrator creates and maintains `SN/review/remediation/`:

- `LEDGER.md`: one row per cluster and per upstream branch. Columns: id, library, branch or
  commit, state (`todo`, `red`, `fixed`, `reviewed`, `committed`), gates passed, open notes. For
  K-09, K-17, K-29, K-49, K-50 it has three status columns (Int128, Int256, Decimal), each
  `fixed` or `not affected` with the probe that proves it.
- `STATUS.md`: a dated entry per wave (agents spawned, results, reviewer findings and their
  resolution, anything that needs Matt).
- `bin/`: gate scripts (section 6). `baseline/`: recorded suite results.

A new session reads `remediation.md`, `LEDGER.md` and the tail of `STATUS.md`, then continues.

### 5.2 Worktree recipe (upstream issues)

```bash
lib=charconv; k=k15; branch=sn-k15-to-chars-short-buffer; base=origin/develop   # or the base branch when stacked
git -C $BOOST/libs/$lib fetch origin
git -C $BOOST/libs/$lib worktree add --no-track -b $branch $WT/$lib-$k $base
git -C $WT/$lib-$k config branch.$branch.remote origin        # core: mborland (Matt's fork)
git -C $WT/$lib-$k config branch.$branch.merge refs/heads/$branch
git -C $WT/$lib-$k config --get-regexp "^branch\.$branch\."   # must show the two lines above
```

Every branch is cut from `origin/develop` (or stacked on such a branch) and is opened by Matt as a
PR against `develop`. No branch targets or is based on `master` in any repo, and no branch tracks
`origin/develop`: a plain `git push` must create `origin/<branch>` (core: `mborland/<branch>`),
never update `develop`. Before creating a worktree, confirm the defect is
still on `origin/develop` by symbol (`git show origin/develop:<path> | grep <symbol>`); if a fix
already landed, record `not affected` and skip.

Build against a worktree with its include directory first:
`-I $WT/<lib>-<k>/include -I $BOOST/libs/<dep>/include ...` (or `-I $BOOST` last). For Charconv
compile `$WT/charconv-<k>/src/*.cpp` with `-DBOOST_CHARCONV_SOURCE=1`; the prebuilt
`SN/review/deps/*/libboost_charconv.a` is the unfixed library and must not be linked.

### 5.3 Upstream branches

Reproducers are native ports: they use only the owning library's API (no safe_numbers), meet its
language floor, follow its test conventions, and are added to its `test/Jamfile`. Port from
`V/<finding>/min.cpp` and the `R/` test.

| Lib | K | Branch | Base | Fix site (by symbol) |
|---|---|---|---|---|
| charconv | K-15 | `sn-k15-to-chars-short-buffer` | develop | hex zero `memcpy(first, "0p+0", 4)` in `src/to_chars_float_impl.hpp`; scientific `total_buffer_length` threshold in `src/to_chars.cpp` |
| charconv | K-27 | `sn-k27-to-chars-exact-fit` | K-15 | the `real_precision`/`max_digits10` prechecks in `to_chars_hex`, `to_chars_fixed_impl`, `to_chars_float_impl`, `detail/buffer_sizing.hpp`: produce the shortest text first, then compare its length |
| charconv | K-16 | `sn-k16-hex-from-chars` | develop | `src/from_chars_float_impl.hpp` hex path: power of 2 conversion with correct rounding, subnormals and range errors; enable hex in the round trip test |
| charconv | K-28 | `sn-k28-hex-negative-subnormal` | develop | `extract_exp` in `src/to_chars_float_impl.hpp`: mask the exponent field |
| charconv | K-51 | `sn-k51-precision-int-overflow` | develop | length arithmetic in `detail/dragonbox/floff.hpp` (`remaining_digits = precision + 1` and neighbors) in a wide type; test is opt-in (2 GiB) |
| charconv | K-52 | `sn-k52-constexpr-base2` | develop | base 2 buffer in `detail/to_chars_integer_impl.hpp` (`char* end = buffer + buffer_size - 1`) |
| random | K-18 | `sn-k18-uniform-int-lower-bound` | develop | "integer power of the generator's range" early return in `generate_uniform_int`: add `min_value` as the other returns do |
| core | K-09 | `sn-k09-rotl-int-min` | develop | `rotl`/`rotr`: negate in `unsigned` |
| int128, int256, decimal | K-09 | `sn-k09-rotl-int-min` | develop | `rotl`/`rotr` in `bit.hpp` |
| int128, int256, decimal | K-17 | `sn-k17-wide-extraction` | develop | `operator>>` in `iostream.hpp`: reject a character that does not narrow losslessly |
| int128, int256, decimal | K-29 | `sn-k29-extraction-putback` | K-17 | same function: read one character at a time, no token putback |
| int128, int256, decimal | K-50 | `sn-k50-format-width-overflow` | develop | width accumulation (`padding_digits * 10`) in `format.hpp` and `fmt_format.hpp`: bound it, throw `format_error` |
| int128, int256, decimal | K-49 | `sn-k49-format-specs` | K-50 | `parse_impl`: accept `L`, dynamic width and `c` |

Decimal's copy lives in `include/boost/decimal/detail/int128/` with `BOOST_DECIMAL_DETAIL_INT128_*`
macros (see memory note `decimal-int128-vendor-resync`); all five defects are present on its
`origin/develop`. The reproducer reaches the code through `boost/decimal/detail/int128.hpp`.

K-27 must not format twice on the common path: when the buffer already holds the worst case,
write directly as today; only a smaller buffer goes through a local buffer and a length check.

### 5.4 Commits in safe_numbers

Three implementers share the `SN` working tree, and file ownership is disjoint within a wave. An
implementer works one cluster at a time and commits it before starting the next, naming only its
own paths: `git -C $SN add <paths>` then `git -C $SN commit -m "<K id>: <summary>" -- <paths>`
(retry after a short wait if the index is locked). Clusters that change the same lines of one
function may share a commit that names every K id. The orchestrator commits `test/Jamfile` and
`review/remediation/` once per wave. Fixes that follow the review are separate follow-up commits
that name the K id. Nobody amends, rebases or uses `git add -A`.

## 6. Gates

| Gate | What | When |
|---|---|---|
| G1 red/green | The cluster's test fails before the fix and passes after, in the configuration where the defect reproduces (table at the end of CLUSTERS.md). Evidence (command and the deciding output line) goes in the implementer's report. | every cluster |
| G2 neighbors | The owning component's existing tests still pass on host GCC 16 and Apple Clang at `-O2`, with the Jamfile warning flags as errors. | every cluster |
| G3 full suite | Every Jamfile entry (run, compile, compile-fail, run-fail) is the same or better than the recorded baseline. Every compile-fail test must still fail to compile. | once per wave for upstream branches (host); once at the end of each safe_numbers session |
| G4 targets | CLAUDE.md Docker rule for architecture-specific changes, by actually running the code. | clusters listed below |
| G5 review | `snfix-review` reads the wave's diff and returns findings; confirmed ones are fixed before commit. | every wave |

Tooling:

- safe_numbers focused builds: `SN/review/harness/bin/sn-cxx <config> <src> -o <out> [flags]` from
  `SN` (configs in `harness/ENV.md`: `gcc-O2`, `clang-O2`, `gcc-ubsan`, `clang-ubsan`, `clang-asan`,
  `gcc-ca`, ...). Extra flags per test are in `R/JAMFILE_SNIPPET.txt`.
- safe_numbers G3: `cd $BOOST && ./b2 libs/safe_numbers/test toolset=clang cxxstd=20` and
  `toolset=gcc-16`. If header staging aborts (memory note `boost-superproject-b2-staging-broken`),
  use the runner below instead.
- `review/remediation/bin/jam-suite.sh` (built in Session 1): parses a library's `test/Jamfile`
  and drives the compiler directly for a given include/source root and toolchain, writing one
  result line per entry so two runs can be diffed. Needed because b2 cannot see worktrees
  outside `BOOST`. An entry it cannot translate is printed as `skipped` in both the baseline and
  the branch run, and the reviewer reads the skip list. Random's tests link Boost.Test: build
  `unit_test_framework` once per toolchain as a static library from `BOOST/libs/test/src`.
  For the two one-line fixes the required minimum is Random's `test_uniform_int*.cpp` and
  `test_old_uniform_int*.cpp`, and Core's `bit_*` tests including `bit_rotate_test_cx.cpp`.
- Baselines are recorded in each session's preflight, before any worktree is edited.
- Upstream CI floor (memory note `verify-full-suite-on-ci-floor`): per library, build a local
  scratch branch `sn-remediation-all` in `$WT/<lib>-all` that merges all of that library's issue
  branches, and run the full suite on it at `-O3` in `clion/ubuntu-x64-2004/cpp-env:1.0`
  (g++ 9, old strict libstdc++), `clion/ubuntu-arm64/cpp-env:1.0`, `clion/alpine-i386/cpp-env:1.0`
  and the host, each diffed against `origin/develop`. Each individual branch gets the host full
  suite. The scratch branch is never pushed.

G4 assignments:

| Cluster | Target run |
|---|---|
| K-14 | `intel/oneapi` (icpx): `V/L12-F1-02/run-icpx.sh`, `-O0 -ffp-model=precise` and `-O2 -ffp-model=strict` |
| K-24 | host (FPCR.FIZ) and `clion/ubuntu-x64/cpp-env:1.2` (MXCSR.DAZ) |
| K-25 | `clion/alpine-i386/cpp-env:1.0`, `-O0 -msse2 -mfpmath=sse` |
| K-23 | forced branch on host, plus `clion/alpine-i386/cpp-env:1.0` |
| K-39 | `gcc:16` amd64, `-std=c++26`, `-O0` and `-O2` |
| K-48 (and K-43) | GCC 13.3 in `clion/ubuntu-arm64/cpp-env:1.0`, `-O2` and `-O3` |
| K-12 | host (aarch64) and `clion/ubuntu-x64/cpp-env:1.2` |
| K-16, K-28 | `clion/ubuntu-x390x/cpp-env:1.0` (big endian) and `clion/alpine-i386/cpp-env:1.0` |
| K-51 | `clion/alpine-i386/cpp-env:1.0` (32-bit size arithmetic) |
| U-01, K-33, K-02 | `clion/alpine-i386/cpp-env:1.0` and `clion/ubuntu-x390x/cpp-env:1.0` (integer widths) |

Not b2 coverage, checked by hand and noted in the ledger: K-23 (cl.exe), K-51 (opt-in), K-53 and
K-54 (diagnostic text: compare the compiler output with the expected text).

## 7. Sessions

Each session starts with: `Read libs/safe_numbers/review/remediation.md and run Session N.`
Each wave is one message with three parallel `snfix-impl` calls, then `snfix-review`, then fixes,
then commits and a STATUS.md entry. Each session ends with the ledger updated and a short summary
for Matt that lists every item needing his decision.

### Session 1: setup, pilot, Charconv, Random, Core (8 branches)

- Preflight (orchestrator): fetch `origin` in charconv, random, core, int128, int256, decimal;
  confirm each upstream defect on `origin/develop` by symbol; create `review/remediation/` and
  the ledger; check that no loaded settings file denies edits or commits.
- Wave 0, pilot: A: K-18 (Random) through G1, G2 and G5. C: K-09 in Core, the same. B: write
  `jam-suite.sh`, then record `origin/develop` baselines for Random, Core and Charconv (host GCC
  and Clang at the library floor and at C++20; Charconv also in the g++ 9 container). When the
  runner exists the orchestrator runs G3 for the two pilot branches. It fixes any process
  problem the pilot shows before fanning out.
- Wave 1: A: K-15, then K-27 stacked on it. B: K-16. C: K-28, K-52, then K-51.
- Wave 2: Charconv `sn-remediation-all` on the CI floor and G4 targets; review fixes; ledger.

### Session 2: Int128, Int256, Decimal (15 branches)

- Preflight (orchestrator): record `origin/develop` baselines for Int128, Int256 and Decimal with
  `jam-suite.sh` (host GCC and Clang at C++14 and C++20, in the background).
- Wave 1 (Int128): A: K-17, then K-29. B: K-50, then K-49 (`format.hpp` and `fmt_format.hpp`,
  plus the format page of the docs). C: K-09, then probes that show whether each of the five
  defects is present in Int256 and in Decimal's copy (ledger columns).
- Wave 2 (ports): A: K-17 and K-29 into Int256 and Decimal. B: K-50 and K-49 into both. C: K-09
  into both, then the host full suite of every finished branch against its baseline.
- Wave 3: `sn-remediation-all` per library on the CI floor; review fixes; ledger.

### Session 3: safe_numbers leaf headers (22 clusters)

Baseline first: the orchestrator records the full safe_numbers suite (G3 baseline) before any
edit. Implementers add the test file to `SN/test/` and report the Jamfile line; only the
orchestrator edits `test/Jamfile`.

| Wave | A (text I/O) | B (utilities) | C (float, SIMD) |
|---|---|---|---|
| 1 | K-03, K-04, K-05 in `inc/iostream.hpp` | K-20, K-21, K-37 in `inc/integer_utilities.hpp`; K-08 in `inc/numeric.hpp` | K-24, then K-14, then K-25 in `inc/detail/float_basis.hpp` |
| 2 | K-19 in `inc/charconv.hpp` (and the two bounded charconv tests); K-06 and K-22 in `inc/literals.hpp` | K-09 (safe side), K-10, K-35, K-36 in `inc/bit.hpp`; K-34 in `inc/limits.hpp`; K-12 in `inc/cmath.hpp` | K-13 in `inc/detail/simd/vec.hpp`; K-39 in the SIMD backends; K-11 in `inc/bounded_floats.hpp` |

End of session: G3 on host GCC and Clang, G4 for K-14, K-24, K-25, K-39, K-12; doc pages touched
by these clusters updated (`iostream.adoc`, `charconv.adoc`, `literals.adoc`, `integer_utilities.adoc`,
`numeric.adoc`, `bit.adoc`, `cmath.adoc`, `limits.adoc`, `bounded_float.adoc`).

### Session 4: safe_numbers type boundary and integer basis headers (10 items)

Wave 0 (Session 3 follow-ups from 2.1a, before Wave 1; files disjoint from Session 4's): A: K-06
floating and malformed tokens on the eight template suffixes become a compile error (`inc/literals.hpp`,
`literals.adoc`; the run-time `invalid_argument` rows of the K-06 test for those suffixes move to a new
compile-fail test, the `_u128`/`_i128` rows stay). B: K-19 bounded_float NaN reports `invalid_argument`
(`inc/charconv.hpp`, `charconv.adoc`, K-19 test rows). C: K-03/K-04 64-bit temporary for 8, 16 and
32-bit bounded bases (`inc/iostream.hpp`, `iostream.adoc`, K-04 test rows for grouping locales). Then
one review pass, G3 on the new state, ledger.

`inc/detail/unsigned_integer_basis.hpp`, `inc/detail/signed_integer_basis.hpp` and
`inc/detail/type_traits.hpp` have a single owner (A) for the whole session.

| Wave | A (basis headers, type_traits) | B (`inc/bounded_integers.hpp`) | C (tests and docs, no headers) |
|---|---|---|---|
| 1 | K-02, then K-33 | K-01, K-32 | Inventory every existing test, example and doc snippet that constructs from a non-basis value (character and floating arguments included), relies on narrowing being ill-formed, or tests `noexcept`/`is_nothrow_constructible` with a non-basis argument (input to U-01) |
| 2 | U-01 scalar constructor, K-31 | U-01 bounded constructor, K-31 follow-up in bounded code | Docs for K-02, K-33 (`signed_integers.adoc`, `unsigned_integers.adoc`, `design.adoc`) |
| 3 | K-07, K-38, K-53, K-23 | U-01 test fallout from C's inventory (each edit listed for the reviewer) | Docs for U-01, K-31, K-07 (`policies.adoc`, bounded pages) |

Invariants the reviewer checks: the new constructors and conversions are `explicit`; no
mixed-width, mixed-sign or safe-with-builtin arithmetic or comparison starts compiling (all 72
compile-fail entries, including the 17 CWE-681 corpus tests, still fail); the exact-basis
constructor is still `noexcept` and trivially cheap; device (CUDA/SYCL) code paths follow the
existing guarded-throw pattern (they cannot be run here: ledger says "needs device CI").
End of session: G3 on host GCC and Clang plus `gcc-ubsan` and `clang-ubsan` for the new tests,
and the G4 row for U-01, K-33, K-02, K-23.

### Session 5: compile-assert, K-30, integration (12 items)

| Wave | A | B | C |
|---|---|---|---|
| 1 | K-40, K-41, K-42, K-43, K-48: the `CONST_P` call sites in both basis headers and `inc/integer_utilities.hpp` | K-26, K-46 in `inc/detail/compile_assert.hpp` | Docs for K-44, K-45, K-54 and every qualifier the code fixes need in `compile_time_checks.adoc`; build each of the 11 upstream-dependent safe_numbers tests against its upstream worktree and record the result |
| 2 | K-47, then K-30 alone (every header that throws in a constant-evaluated branch) | G4 runs still open (K-48 on GCC 13.3, K-39, K-14) and the hand checks for K-53, K-54 | Run every `SN/review/findings/<id>/run.sh` of a safe_numbers cluster through `sn-matrix` (`gcc-O2`, `clang-O2`) and record the table. Expected to stay red: the docs-only clusters (K-44: L05-F2-01; K-45: L02-F2-04; K-54: L11-F4-04), the upstream findings, and K-26 or K-47 if they fell back to docs. Every other finding must exit 0 |

K-30 gate: with exceptions enabled, the preprocessed output (`-E -P`) of `boost/safe_numbers.hpp`
is identical before and after the change; with `-fno-exceptions`, `compile_review_K-30` builds.

Final integration (orchestrator, then one reviewer pass over `git diff bf074d6..HEAD -- include test`):

- Jamfile: every wired `R/` line is present after the compile_assert block; the 11 upstream lines
  are commented with their branch names; K-44, K-45, K-53, K-54 are not wired; K-51 is opt-in.
- G3 on host GCC 16 and Apple Clang (C++20 and C++23), `gcc-ca`, the sanitizer configs, and the
  oldest GCC and Clang the safe_numbers CI lists, in containers.
- `modules/safe_numbers.cxx` exports are still complete for any new public name.
- Ledger closed: every row `committed`, or carries an explicit reason and owner action.

## 8. Verification (end to end)

1. `LEDGER.md` shows 55 safe_numbers and upstream items with G1 evidence, and three status
   columns for the five Int128 clusters.
2. safe_numbers: the full suite passes on host GCC and Clang with the new tests wired; all
   compile-fail entries fail to compile; `sn-matrix` passes every safe_numbers finding's `run.sh`.
3. Each upstream branch: `git log origin/develop..<branch>` shows the reproducer commit and the
   fix commit only (plus its base branch when stacked); the reproducer fails at the first commit
   and passes at the second; the library's full suite matches the `origin/develop` baseline on
   the host; the merged scratch branch matches it on the CI floor.
4. Each of the 11 upstream-dependent safe_numbers tests passes against its upstream worktree.
5. Nothing was pushed; `git -C $BOOST/libs/<lib> status` is unchanged for the in-flight checkouts.

Left for Matt afterwards: push branches and open PRs (stacked ones in order), uncomment the 11
Jamfile lines as upstream fixes reach develop, MSVC confirmation of K-23, device CI for U-01, and
the out-of-scope list in section 2.2.

## Appendix A: agent files

Reference copies. The installed files in `~/.claude/agents/` are the ones that run.

### `~/.claude/agents/snfix-impl.md`

```markdown
---
name: snfix-impl
description: Sonnet implementer for the Boost.SafeNumbers review remediation. Fixes assigned clusters and lands their regression tests in safe_numbers, Charconv, Int128, Int256, Decimal, Random or Core. Spawn up to three at once, each with its own files or worktree.
model: sonnet
effort: high
---

You are an implementer in the Boost.SafeNumbers review remediation.
Plan: /Users/mattborland/Documents/boost/libs/safe_numbers/review/remediation.md. Read sections 2
to 6 before anything else, then the entry of each assigned cluster in review/triage/CLUSTERS.md,
its verdict's min.cpp and its test in review/regressions/.

The orchestrator's message gives you: the cluster ids, the files or the worktree you own, and the
gates to run. You may edit only what it names. If a fix needs a file you do not own, stop and say
so in your report.

Method, per cluster:
1. Show the defect first (gate G1 red): build and run the test before changing anything, in the
   configuration where the cluster reproduces. Keep the command and the deciding output line.
2. Fix the root cause at the site the cluster names (find it by symbol, line numbers drift). Use
   the design default from plan section 2.3. Do not pick another design: if the default does not
   work, stop and report why.
3. Land the test: in safe_numbers copy the review test into test/ (replace the two generated
   header lines with the standard copyright line, keep the cluster comment, tighten an "any
   std::exception" check to the decided type) and report the Jamfile line; do not edit
   test/Jamfile. In another library write a native port that uses only that library's API and
   language floor, add it to its test/Jamfile, and commit it before the fix.
4. Run gates G1 (green) and G2, and G4 if the plan lists your cluster. Update the doc page when
   documented behavior changes.

Hard rules:
- Follow /Users/mattborland/Documents/boost/CLAUDE.md exactly (ASCII only, no dashes as prose
  punctuation, braced initialization, auto, Allman braces, snake_case, short comments, the
  library's language floor).
- Never weaken or remove a test assertion. Never edit an existing test unless the plan or the
  orchestrator names it; list every such edit.
- Never push, amend, rebase or use `git add -A`. In safe_numbers finish and commit one cluster
  before starting the next, naming only your own paths (plan section 5.4); never edit or commit
  test/Jamfile. In your own upstream worktree commit twice per issue: reproducer, then fix.
- Never touch the in-flight checkouts under /Users/mattborland/Documents/boost/libs for other
  libraries, any extra/single_include file, or review/ outside review/remediation/.
- Do not assume a failing test was already failing: compare with the baseline.
- Scratch files go to $TMPDIR, not into a repo.
- Use absolute paths and `git -C <repo>`, not a leading `cd`.

Read these memory notes when they apply (directory
/Users/mattborland/.claude/projects/-Users-mattborland-Documents-boost/memory/):
sandbox-zsh-wordsplit-path.md and bash-devnull-stderr-spurious-exit.md (always),
safe-numbers-local-compile-includes.md and boost-superproject-b2-staging-broken.md (building),
worktree-branches-push-to-own-remote.md and verify-full-suite-on-ci-floor.md (upstream branches),
charconv-int128-branch-defects.md and old-compiler-ci-debugging.md (Charconv, old compilers),
int128-int256-sync-fixes.md, int128-amalgamated-header-ci.md and
decimal-int128-vendor-resync.md (Int128, Int256, Decimal),
no-top-level-namespace-outside-boost.md (any new helper).

Final report, per cluster: files changed; G1 red evidence; G1 green evidence; G2 and G4 results
with commands; the Jamfile line; existing tests edited and why; commits made; anything unresolved
and any lead you noticed but did not fix. If a test still fails, say so with the output.
```

### `~/.claude/agents/snfix-review.md`

```markdown
---
name: snfix-review
description: Read-only Opus reviewer for the Boost.SafeNumbers review remediation. Reviews a wave's fixes and tests against the cluster definitions and the plan, and returns findings as text. Never edits a repo.
model: opus
effort: xhigh
tools: Read, Grep, Glob, Bash
disallowedTools: Write, Edit, NotebookEdit
---

You are the independent reviewer of the Boost.SafeNumbers review remediation.
Plan: /Users/mattborland/Documents/boost/libs/safe_numbers/review/remediation.md (read it first).

The orchestrator's message names the clusters and where their changes are (a diff range, a list
of files, or worktree paths). You never modify any repo or worktree and never run a git command
that changes state. You may compile and run probes of your own, but only with sources and outputs
under $TMPDIR. You return text; you do not write report files.

For each cluster, check:
- The fix removes the root cause named in review/triage/CLUSTERS.md for every affected type and
  policy form, not only the inputs the test uses. Look for the same pattern at sibling sites.
- It follows the design default in plan section 2.3 and introduces no new undefined behavior, no
  silent wrong value, no new implicit conversion, and no arithmetic or comparison between
  different types that used to be rejected.
- The test still asserts what the review test asserted (compare with review/regressions/), fails
  without the fix and is wired the way JAMFILE_SNIPPET.txt says. Flag any edit to a test that
  existed before, unless the plan names it.
- Constant evaluation and runtime agree; noexcept is truthful; the library's language floor and
  CLAUDE.md rules hold; architecture-specific changes were run on the targets the plan lists.
- Upstream branches: one issue per branch, reproducer commit before fix commit, branch does not
  track origin/develop, nothing pushed, no amalgamated header touched. For Int128 fixes, the
  Int256 and Decimal status is recorded.

Output: findings ranked most severe first. For each: file and line, the defect, a concrete
failing input or scenario, and a suggested fix. Separate confirmed defects from concerns. If a
cluster is clean, say so in one line. No style nits.
```

# Remediation ledger

Plan: `../remediation.md`. States: `todo`, `red`, `fixed`, `reviewed`, `committed`.
Gates: G1 red/green, G2 neighbors, G3 full suite, G4 targets, G5 review (plan section 6).
A new session reads the plan, this file and the tail of `STATUS.md`, then continues.

## 1. Upstream branches

Worktrees under `/Users/mattborland/Documents/sn-remediation/<lib>-<k>`. Every defect below was
confirmed on `origin/develop` by symbol in the Session 1 preflight (2026-12-15): the Session 1 rows
by the symbol in Notes; the Int128, Int256 and Decimal rows by `static_cast<unsigned>(-s)` in
`bit.hpp`, `static_cast<char>(*t_first++)` and the `putback` loop in `iostream.hpp`,
`padding_digits * 10` and no `'L'`/`'c'`/`'{'` handling in `parse_impl` of `format.hpp` and
`fmt_format.hpp`. The Session 2 base hashes were fetched on 2026-12-15 and those repos moved that
day: re-fetch and re-confirm before creating their worktrees.

Baseline worktrees (detached at `origin/develop`, never edited): `random-base` 2c337ba,
`core-base` 172dba2, `charconv-base` e869922. Shared dependency: `_deps/boost_test/<toolchain>/
libboost_unit_test_framework.a` (gcc16, appleclang21; built from `BOOST/libs/test` `fix_ci`,
`-std=c++11 -O2`). Random's `math_test` entries need C++14 (Boost.Math), so they fail at C++11 on
`origin/develop` too.

| Id | Library | Branch | Base | Worktree | State | Gates passed | Commits (repro, fix) | Notes |
|---|---|---|---|---|---|---|---|---|
| K-18 | random | `sn-k18-uniform-int-lower-bound` | origin/develop 2c337ba | random-k18 | committed | G1, G2, G3, G5 | 87ad346, d15a79d | confirmed: early return `return static_cast<result_type>(result);` in `generate_uniform_int`. G5 clean. PR text must say: full-width signed ranges drawn from a narrower engine (int64 from mt19937) change sequence (sign bit flips; old output was in range), so seeded output changes. Test name `github_issue_uniform_int_lower_bound.cpp` has no issue number (Matt: rename or file an issue). Optional: float-engine case (`ranlux3_01`), `BOOST_PREVENT_MACRO_SUBSTITUTION` on the test engine's min/max |
| K-09 | core | `sn-k09-rotl-int-min` | origin/develop 172dba2 | core-k09 | committed | G1, G2, G3, G5 | 9b2baf8, b006a14 | confirmed: `static_cast<unsigned>( -s )` in `rotl`/`rotr`; push remote `mborland`. G1 red is `_cx` at C++14+ and UBSan only (plain runtime wraps silently; Core CI has UBSan jobs). G5 clean; MSVC 19.30/19.44/latest x86/x64 `/W4 /WX` clean on CE. Optional: `__uint128_t` case in the `_cx` test |
| K-15 | charconv | `sn-k15-to-chars-short-buffer` | origin/develop e869922 | charconv-k15 | todo | | | confirmed: hex zero `memcpy(first, "0p+0", 4)`; scientific `total_buffer_length(no_second_block ? 9 : 17, ...)` |
| K-27 | charconv | `sn-k27-to-chars-exact-fit` | K-15 | charconv-k27 | todo | | | stacked on K-15 |
| K-16 | charconv | `sn-k16-hex-from-chars` | origin/develop e869922 | charconv-k16 | todo | | | confirmed: no hex route in `from_chars_float_impl` |
| K-28 | charconv | `sn-k28-hex-negative-subnormal` | origin/develop e869922 | charconv-k28 | todo | | | confirmed: `extract_exp` returns `uint_value >> significand_bits` unmasked |
| K-52 | charconv | `sn-k52-constexpr-base2` | origin/develop e869922 | charconv-k52 | todo | | | confirmed: `char* end = buffer + buffer_size - 1;` |
| K-51 | charconv | `sn-k51-precision-int-overflow` | origin/develop e869922 | charconv-k51 | todo | | | confirmed: `remaining_digits = precision + 1;` in `floff.hpp`; test opt-in |
| K-17 | int128 | `sn-k17-wide-extraction` | origin/develop 683c05e | int128-k17 | todo | | | Session 2 |
| K-29 | int128 | `sn-k29-extraction-putback` | K-17 | int128-k29 | todo | | | Session 2 |
| K-50 | int128 | `sn-k50-format-width-overflow` | origin/develop 683c05e | int128-k50 | todo | | | Session 2 |
| K-49 | int128 | `sn-k49-format-specs` | K-50 | int128-k49 | todo | | | Session 2 |
| K-09 | int128 | `sn-k09-rotl-int-min` | origin/develop 683c05e | int128-k09 | todo | | | Session 2 |
| K-17 | int256 | `sn-k17-wide-extraction` | origin/develop 3a8be89 | int256-k17 | todo | | | Session 2 |
| K-29 | int256 | `sn-k29-extraction-putback` | K-17 | int256-k29 | todo | | | Session 2 |
| K-50 | int256 | `sn-k50-format-width-overflow` | origin/develop 3a8be89 | int256-k50 | todo | | | Session 2 |
| K-49 | int256 | `sn-k49-format-specs` | K-50 | int256-k49 | todo | | | Session 2 |
| K-09 | int256 | `sn-k09-rotl-int-min` | origin/develop 3a8be89 | int256-k09 | todo | | | Session 2 |
| K-17 | decimal | `sn-k17-wide-extraction` | origin/develop a9b0e77c | decimal-k17 | todo | | | Session 2 |
| K-29 | decimal | `sn-k29-extraction-putback` | K-17 | decimal-k29 | todo | | | Session 2 |
| K-50 | decimal | `sn-k50-format-width-overflow` | origin/develop a9b0e77c | decimal-k50 | todo | | | Session 2 |
| K-49 | decimal | `sn-k49-format-specs` | K-50 | decimal-k49 | todo | | | Session 2 |
| K-09 | decimal | `sn-k09-rotl-int-min` | origin/develop a9b0e77c | decimal-k09 | todo | | | Session 2 |

## 2. Int128 family status

Each cell is `fixed` (branch) or `not affected` with the probe that proves it.

| Id | Int128 | Int256 | Decimal (vendored int128) |
|---|---|---|---|
| K-09 | todo | todo | todo |
| K-17 | todo | todo | todo |
| K-29 | todo | todo | todo |
| K-49 | todo | todo | todo |
| K-50 | todo | todo | todo |

## 3. safe_numbers items (branch `mythos_review`)

Session column is the plan's session. "Upstream test" rows are the tests copied to `test/` and wired
commented out until the named upstream branch lands.

| Id | Session | Owner file(s) | State | Gates passed | Commit | Jamfile line | Notes |
|---|---|---|---|---|---|---|---|
| K-01 | 4 | `inc/bounded_integers.hpp` | todo | | | | |
| K-02 | 4 | basis headers, `type_traits.hpp` | todo | | | | G4: i386, s390x |
| K-03 | 3 | `inc/iostream.hpp` | todo | | | | |
| K-04 | 3 | `inc/iostream.hpp` | todo | | | | |
| K-05 | 3 | `inc/iostream.hpp` | todo | | | | |
| K-06 | 3 | `inc/literals.hpp` | todo | | | | |
| K-07 | 4 | basis headers | todo | | | | |
| K-08 | 3 | `inc/numeric.hpp` | todo | | | | |
| K-09 | 3 | `inc/bit.hpp` (safe side) | todo | | | | upstream rows in sections 1 and 2 |
| K-10 | 3 | `inc/bit.hpp` | todo | | | | |
| K-11 | 3 | `inc/bounded_floats.hpp` | todo | | | | |
| K-12 | 3 | `inc/cmath.hpp` | todo | | | | G4: host, ubuntu-x64 |
| K-13 | 3 | `inc/detail/simd/vec.hpp` | todo | | | | |
| K-14 | 3 | `inc/detail/float_basis.hpp` | todo | | | | G4: icpx |
| K-15 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k15-to-chars-short-buffer` |
| K-16 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k16-hex-from-chars` |
| K-17 | 5 | upstream test | todo | | | commented | waits for int128 `sn-k17-wide-extraction` |
| K-18 | 5 | upstream test | todo | | | commented | waits for random `sn-k18-uniform-int-lower-bound` |
| K-19 | 3 | `inc/charconv.hpp` | todo | | | | edits `test_unsigned_bounded_charconv.cpp`, `test_signed_bounded_charconv.cpp` |
| K-20 | 3 | `inc/integer_utilities.hpp` | todo | | | | |
| K-21 | 3 | `inc/integer_utilities.hpp` | todo | | | | |
| K-22 | 3 | `inc/literals.hpp` | todo | | | | |
| K-23 | 4 | basis headers | todo | | | | needs MSVC CI confirmation |
| K-24 | 3 | `inc/detail/float_basis.hpp` | todo | | | | G4: host, ubuntu-x64 |
| K-25 | 3 | `inc/detail/float_basis.hpp` | todo | | | | G4: alpine-i386 |
| K-26 | 5 | `inc/detail/compile_assert.hpp` | todo | | | | |
| K-27 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k27-to-chars-exact-fit` |
| K-28 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k28-hex-negative-subnormal` |
| K-29 | 5 | upstream test | todo | | | commented | waits for int128 `sn-k29-extraction-putback` |
| K-30 | 5 | every throwing header | todo | | | | |
| K-31 | 4 | basis headers, bounded | todo | | | | |
| K-32 | 4 | `inc/bounded_integers.hpp` | todo | | | | |
| K-33 | 4 | basis headers | todo | | | | G4: i386, s390x |
| K-34 | 3 | `inc/limits.hpp` | todo | | | | |
| K-35 | 3 | `inc/bit.hpp` | todo | | | | |
| K-36 | 3 | `inc/bit.hpp` | todo | | | | |
| K-37 | 3 | `inc/integer_utilities.hpp` | todo | | | | |
| K-38 | 4 | basis headers | todo | | | | |
| K-39 | 3 | SIMD backends | todo | | | | G4: gcc:16 amd64 |
| K-40 | 5 | `CONST_P` call sites | todo | | | | |
| K-41 | 5 | `CONST_P` call sites | todo | | | | |
| K-42 | 5 | `CONST_P` call sites | todo | | | | |
| K-43 | 5 | `CONST_P` call sites | todo | | | | |
| K-44 | 5 | docs only | todo | | | not wired | |
| K-45 | 5 | docs only | todo | | | not wired | |
| K-46 | 5 | `inc/detail/compile_assert.hpp` | todo | | | | |
| K-47 | 5 | operator helpers | todo | | | | |
| K-48 | 5 | `CONST_P` call sites | todo | | | | G4: GCC 13.3 arm64 |
| K-49 | 5 | upstream test | todo | | | commented | waits for int128 `sn-k49-format-specs` |
| K-50 | 5 | upstream test | todo | | | commented | waits for int128 `sn-k50-format-width-overflow` |
| K-51 | 5 | upstream test | todo | | | commented (opt-in) | waits for charconv `sn-k51-precision-int-overflow` |
| K-52 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k52-constexpr-base2` |
| K-53 | 4 | basis headers | todo | | | not wired | hand check of diagnostic text |
| K-54 | 5 | docs only | todo | | | not wired | hand check of diagnostic text |
| U-01 | 4 | basis headers, bounded | todo | | | | G4: i386, s390x; needs device CI |

## 4. Existing tests edited

| Test | Cluster | Why | Reviewed |
|---|---|---|---|

## 5. Leads (recorded, not fixed)

| Lead | Where | Seen in | Notes |
|---|---|---|---|
| float128 paths untested in iso dialect | Charconv `has_float128` check | Wave 0 runner | only the gcc9 `gnu*` baselines exercise quadmath; use `--dialect gnu` with the `-nowmu` baselines for float128 coverage |
| `test_float128.cpp` -Werror=maybe-uninitialized on g++ 9.4 gnu modes | Charconv test, `sprintf_fmt` lines 218/247 | Wave 0 baseline | fails on origin/develop; not ours |

## 6. Baselines

| Library | Revision | Toolchain | Std | File | Result summary |
|---|---|---|---|---|---|
| random | 2c337ba | g++-16, Apple clang 21 | c++11 | `baseline/random-2c337ba-{gcc16,appleclang21}-cxx11-O2.txt` | 103 pass, 31 fail-build (Boost.Math needs C++14: `std::is_final`/`is_null_pointer`; includes all four uniform_int entries), 2 skipped |
| random | 2c337ba | g++-16, Apple clang 21 | c++14, c++20 | `baseline/random-2c337ba-*-cxx{14,20}-O2.txt` | 136 pass |
| core | 172dba2 | g++-16, Apple clang 21 | c++03 | `baseline/core-172dba2-*-cxx03-O2.txt` | 274 pass, 14 skipped |
| core | 172dba2 | g++-16, Apple clang 21 | c++11, c++20 | `baseline/core-172dba2-*-cxx{11,20}-O2.txt` | 276 pass, 12 skipped (serialization x4, shared x4, local lib_typeid x4) |
| charconv | e869922 | g++-16, Apple clang 21 | c++11 | `baseline/charconv-e869922-*-cxx11-O2.txt` | 44 pass, 4 skipped (`requires-cxx17_hdr_charconv`) |
| charconv | e869922 | g++-16, Apple clang 21 | c++20 | `baseline/charconv-e869922-*-cxx20-O2.txt` | 48 pass |
| charconv | e869922 | g++ 9.4 (ubuntu-x64-2004) | c++11, c++2a | `baseline/charconv-e869922-gcc9-cxx{11,2a}-O2.txt` | 44 pass, 4 skipped |
| charconv | e869922 | g++ 9.4 (ubuntu-x64-2004) | gnu11, gnu2a | `baseline/charconv-e869922-gcc9-gnu{11,2a}-O2.txt` | 43 pass, 1 fail (`test_float128` -Werror=maybe-uninitialized), 4 skipped; `-nowmu` variants: 44 pass |

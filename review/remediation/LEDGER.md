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
| K-18 | random | `sn-k18-uniform-int-lower-bound` | origin/develop 2c337ba | random-k18 | committed | G1, G2, G3 host, G3 CI floor, G5 | 87ad346, d15a79d | confirmed: early return `return static_cast<result_type>(result);` in `generate_uniform_int`. G5 clean. PR text must say: full-width signed ranges drawn from a narrower engine (int64 from mt19937) change sequence (sign bit flips; old output was in range), so seeded output changes. Test name `github_issue_uniform_int_lower_bound.cpp` has no issue number (Matt: rename or file an issue). CI floor -O3 (g++ 9.4, g++ 13.3 arm64, g++ 14.2 i386, g++-16, Apple clang 21; c++14 and c++20, g++ 9.4 c++2a): 0 regressions, only the new test added. Optional: float-engine case (`ranlux3_01`), `BOOST_PREVENT_MACRO_SUBSTITUTION` on the test engine's min/max |
| K-09 | core | `sn-k09-rotl-int-min` | origin/develop 172dba2 | core-k09 | committed | G1, G2, G3 host, G3 CI floor, G5 | 9b2baf8, b006a14 | confirmed: `static_cast<unsigned>( -s )` in `rotl`/`rotr`; push remote `mborland`. G1 red is `_cx` at C++14+ and UBSan only (plain runtime wraps silently; Core CI has UBSan jobs). G5 clean; MSVC 19.30/19.44/latest x86/x64 `/W4 /WX` clean on CE. CI floor -O3 (g++ 9.4, g++ 13.3 arm64, g++ 14.2 i386, g++-16, Apple clang 21; c++11 and c++20, g++ 9.4 c++2a; plus g++ 9.4 c++03 and g++ 5.5 armv7 (`gcc:5`) c++03 and c++11): 0 regressions, only the two new tests added. Core CI goes back to gcc-4.4 c++98, which was not run. Optional: `__uint128_t` case in the `_cx` test |
| K-15 | charconv | `sn-k15-to-chars-short-buffer` | origin/develop e869922 | charconv-k15 | committed | G1, G2, G3 host, G5, G3 CI floor (merged) | 6832f9f, af21ab9 | confirmed: hex zero `memcpy(first, "0p+0", 4)`; scientific `total_buffer_length(no_second_block ? 9 : 17, ...)`. Fix checks the exponent suffix after the digits (threshold cannot know the final exponent); 1.09M probes: no buffer newly rejected. G5 clean for f32/f64 (exhaustive float, all formats); merged alone it leaves the long double/__float128/16-bit no-precision overruns that only K-27 removes |
| K-27 | charconv | `sn-k27-to-chars-exact-fit` | K-15 | charconv-k27 | committed | G1, G2, G3 host, containers (x64 80-bit/float128/float16, arm64 128-bit, ppc64le ieeelongdouble and IBM128 compile, g++ 9.4), G5, G3 CI floor (merged) | e0f1b22, fb1fc45, 7fafbd2, 2f7331f (G5: test guard for unsupported long double; nonfinite helpers count the sign once, return {last, value_too_large}), 0dd2dab (G5: local buffer in a BOOST_NOINLINE helper; direct-path frames back to base size), 31ad724 (CI floor: gate infinity on has_infinity; g++ 9 has no numeric_limits<__float128>), f70fd67 (Wave 2 G5: size_t Size; explicit __float128 non-finite values; sign and exact sNaN text checks), 9352b22 (final G5: 16-bit finite sweeps removed, printf varargs lead; 16-bit non-finite kept) | stacked on K-15 (af21ab9). PR text: 2f7331f also fixes a pre-existing defect reachable with an explicit precision (negative sNaN of __float128/binary128 long double: 11 chars with an uninitialized last byte; positive sNaN short buffer returned ptr == first); Matt may split it out. THREE commits: 7fafbd2 fixes a duplicate `worst_case_size<long double>` specialization when long double is __float128 (ppc64le -mabi=ieeelongdouble). fb1fc45 also edits the branch's own new test (drops long double/float128 literal asserts: x64 80-bit prints `1.5L` as "1", pre-existing). Fixed format with typical buffers always takes the local buffer (worst case 332 double, 5120 long double/float128 bytes on the stack) |
| K-16 | charconv | `sn-k16-hex-from-chars` | origin/develop e869922 | charconv-k16 | committed | G1, G2, G3 host, G4 (s390x, i386; extra x64 quadmath, g++ 9.4 -O3), G5, G3 CI floor (merged) | cb6a39b, 087f5a7, 031b2e5 (expectation correction), f00d3b1 (G5: last < first guard, C4127, Allman), 9937a92 (G5: restore bfloat16 and 16-bit bv hex round trips), 73766c2 (G5: doc 16-bit range errors) | confirmed: no hex route in `from_chars_float_impl`. New `detail/from_chars_hex_float.hpp` scanner (32 hex digits, sticky, ties to even), hex branches for every float type; parser.hpp untouched (test_parser pins it). Range errors mirror the decimal path. Edge behaviour changes: `0x1p3` reads 0 and stops at `x` (as std::from_chars); `.` and `-` alone now invalid_argument (were success); malformed exponent leaves ptr before `p`. Doc `from_chars.adoc` example value corrected. Fuzz: 3M strings, 0 mismatches vs strtod/strtof/strtold (base: 5.1M). cb6a39b and 087f5a7 lack attribution trailers (the later four have them) |
| K-28 | charconv | `sn-k28-hex-negative-subnormal` | origin/develop e869922 | charconv-k28 | committed | G1, G2, G3 host, G4 (s390x, i386), G5, G3 CI floor (merged) | c8cd817, af6ace1, d63de8c (test comment, G5) | confirmed: `extract_exp` returns `uint_value >> significand_bits` unmasked |
| K-52 | charconv | `sn-k52-constexpr-base2` | origin/develop e869922 | charconv-k52 | committed | G1, G2, G3 host, G5, G3 CI floor (merged) | 3f9cb12, a847182, 62cb1e4 | confirmed: `char* end = buffer + buffer_size - 1;`. THREE commits: the third trims constexpr step count (MSVC 100k limit); Matt may squash 1 and 3. G5 clean (runtime output byte-identical all bases/widths). First constexpr to_chars test in Charconv's suite: needs MSVC/clang-win CI confirmation (about 20k clang steps per static_assert) |
| K-51 | charconv | `sn-k51-precision-int-overflow` | origin/develop e869922 | charconv-k51 | committed | G1 (UBSan, huge opt-in incl. hex), G2, G3 host, G4 i386, G5, G3 CI floor (merged) | a24ff14, e3ca550, b2efd57 (G5: hex length in long long; 4 int casts) | confirmed: `remaining_digits = precision + 1;` in `floff.hpp`. Default test `to_chars_float_precision_overflow.cpp` is red only under UBSan (Charconv CI has UBSan jobs); `to_chars_float_huge_precision.cpp` opt-in: one-line requirement + `explicit`, `BOOST_CHARCONV_HUGE_BUFFER_TEST`; i386 skips by design |
| all | charconv | `sn-remediation-all` (scratch, no upstream, never push) | origin/develop e869922 + no-ff merges of k27 (with k15), k16, k28, k52, k51 | charconv-all | CI floor | G3 CI floor at 6692966: 10 configurations, 0 regressions, 0 fail, 6 new tests pass | merges only | rerun `bin/ci-floor.sh <root> charconv-all` after any branch change. At c03ab93 (K-27 9352b22): c++23 on g++-16 and x64 g++ 14: 0 regressions, 6 new tests pass |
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
| K-09 | 3 | `inc/bit.hpp` (safe side) | todo | | | | upstream rows in sections 1 and 2. Core branch committed (Session 1); review test minus its u128 lines compiles against `core-k09` |
| K-10 | 3 | `inc/bit.hpp` | todo | | | | |
| K-11 | 3 | `inc/bounded_floats.hpp` | todo | | | | |
| K-12 | 3 | `inc/cmath.hpp` | todo | | | | G4: host, ubuntu-x64 |
| K-13 | 3 | `inc/detail/simd/vec.hpp` | todo | | | | |
| K-14 | 3 | `inc/detail/float_basis.hpp` | todo | | | | G4: icpx |
| K-15 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k15-to-chars-short-buffer`; review test passes against `charconv-all` (Session 1) |
| K-16 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k16-hex-from-chars`; review test passes against `charconv-all` (Session 1) |
| K-17 | 5 | upstream test | todo | | | commented | waits for int128 `sn-k17-wide-extraction` |
| K-18 | 5 | upstream test | todo | | | commented | waits for random `sn-k18-uniform-int-lower-bound`; review test passes against `random-k18` (Session 1) |
| K-19 | 3 | `inc/charconv.hpp` | todo | | | | edits `test_unsigned_bounded_charconv.cpp`, `test_signed_bounded_charconv.cpp` |
| K-20 | 3 | `inc/integer_utilities.hpp` | todo | | | | |
| K-21 | 3 | `inc/integer_utilities.hpp` | todo | | | | |
| K-22 | 3 | `inc/literals.hpp` | todo | | | | |
| K-23 | 4 | basis headers | todo | | | | needs MSVC CI confirmation |
| K-24 | 3 | `inc/detail/float_basis.hpp` | todo | | | | G4: host, ubuntu-x64 |
| K-25 | 3 | `inc/detail/float_basis.hpp` | todo | | | | G4: alpine-i386 |
| K-26 | 5 | `inc/detail/compile_assert.hpp` | todo | | | | |
| K-27 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k27-to-chars-exact-fit`; review test passes against `charconv-all` (Session 1) |
| K-28 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k28-hex-negative-subnormal`; review test passes against `charconv-all` (Session 1) |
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
| K-51 | 5 | upstream test | todo | | | commented (opt-in) | waits for charconv `sn-k51-precision-int-overflow`; review test passes against `charconv-all` with a 2 GiB buffer (Session 1) |
| K-52 | 5 | upstream test | todo | | | commented | waits for charconv `sn-k52-constexpr-base2`; review test compiles on Apple clang against `charconv-all` (Session 1) |
| K-53 | 4 | basis headers | todo | | | not wired | hand check of diagnostic text |
| K-54 | 5 | docs only | todo | | | not wired | hand check of diagnostic text |
| U-01 | 4 | basis headers, bounded | todo | | | | G4: i386, s390x; needs device CI |

## 4. Existing tests edited

| Test | Cluster | Why | Reviewed |
|---|---|---|---|
| charconv `test/roundtrip.cpp` | K-16 | plan-named: hex added to the round trip (random, boundary, extreme values; 1024 positive subnormals); 16-bit hex added in cb6a39b, removed in 087f5a7, then bfloat16 random and both 16-bit bv hex lines restored in 9937a92; only the float16 random hex lines stay out (hex zero and inf ptr leads) | G5 confirmed (Wave 1 part 3, Wave 2) |
| charconv `test/from_chars_float.cpp` `simple_hex_scientific_test` | K-16 | orchestrator ruling: its expectations pinned the bug (`1.3a2bp-10` == `80427e-14L`, `1.234p-10` == `4660e-13L`); corrected to `ldexp(80427, -26)`, `ldexp(4660, -22)` in 031b2e5. Not named by the plan; Matt to confirm | G5 confirmed values (Wave 1 part 3) |
| charconv `test/to_chars_float_exact_fit.cpp` | K-27 | the branch's own new test, edited in its fix commit fb1fc45 (long double/float128 literal asserts dropped: x64 80-bit prints `1.5L` as "1", ryu general lead) and extended in 2f7331f, 31ad724, f70fd67 | G5 confirmed (Wave 1 part 2: not a weakened K-27 check) |

## 5. Leads (recorded, not fixed)

| Lead | Where | Seen in | Notes |
|---|---|---|---|
| 16-bit printf fallback passes `_Float16`/`__bf16` through C varargs (no promotion): nondeterministic text (zero in scientific at least) | Charconv `fallback_routines.hpp:27` from `to_chars_16_bit_float_impl` (`src/to_chars_float_impl.hpp` ~956) | Session 1 final review (f70fd67) | breaks any C++23 16-bit sweep on x86-64 GCC (gcc-13 cxxstd 23 CI job); fix: pass `static_cast<float>(value)` or handle zero first; separate branch |
| 16-bit `issignaling` compares raw bits without masking the sign; float16 range `[0x7D00, 0x7E00)` covers half the sNaN encodings (negative float16 sNaN prints `-nan(ind)`) | Charconv `detail/issignaling.hpp` | Wave 2 G5 | base too |
| long double hex with an explicit precision rejects buffers that hold the text (348 cases x64/i386 80-bit, 888 arm64 binary128; precision 0..40) | Charconv `buffer_size < get_real_precision<long double>(precision)` ignores precision | Wave 2 G5 | base same counts; nothing written past last |
| `to_chars_16_bit_float_impl` has no `first >= last` check; other paths unaudited | Charconv | Wave 1 A follow-up | |
| Hex-mode inf/nan parse ptr short (`inf` ptr 2 vs std 3, `infinity` 2 vs 8, `nan(snan)` 4 vs 9) | Charconv `parser.hpp:114-161` | Wave 1 G5 (K-16 review) | refines the Wave 1 B inf ptr lead |
| roundtrip.cpp float16 random block only generates inf or 0 (`pow(1.0F16, -16)` is 1) | Charconv test | Wave 1 G5 | weak coverage |
| Decimal path for long double and __float128 accepts `.` and `-` alone as success; reversed range overreads in general mode for double (fast_float) | Charconv parser / fast_float | Wave 1 G5 | base behavior |
| Decimal 16-bit from_chars underflows silently (success, 0) and double-rounds (decimal -> float -> 16-bit) | Charconv | Wave 1 G5 | hex path (K-16) now reports result_out_of_range |
| icpx fast-math: `to_chars(denorm_min, hex)` writes `0p+0` (DAZ) | Charconv under icpx defaults | Wave 1 G5 | CI's icpx job runs only sycl_jamfile |
| `test_float128.cpp` fails on ppc64le IBM128 + quadmath ("Invalid mixing") and under -Werror on g++ 14 x64 (maybe-uninitialized); `github_issue_152.cpp` ambiguous `to_chars(long double)` on Fedora IEEE128 without quadmath | Charconv tests | Wave 1 G5 | base |
| SAFE_NUMBERS-VISIBLE: inf/NaN in `chars_format::fixed` without a precision print garbage digits (double inf -> 309 digits, NaN -> `2696539702293474`, float inf -> `340282370000000000000000000000000000000`, NaN -> `51042355`) | Charconv no-precision fixed branch calls `to_chars_fixed_impl` without a nonfinite check | Wave 1 G5 (K-15/K-27 review) | silent wrong text for f32/f64 through safe_numbers' to_chars; separate upstream issue (Matt) |
| General format without a precision truncates the fraction for ryu types (`1.5L` -> "1", `-0.0L` -> "-", float16 1.5 -> "1") | Charconv `ryu_generic_128.hpp:439` treats precision -1 as a precision (since 2024-10) | Wave 1 G5 | 80/128-bit long double, __float128, float16, bfloat16 |
| Scientific zero for ryu types goes through printf (`0.000000e+00`); float16/bfloat16 +-0 passes a 16-bit float through varargs and prints run-dependent garbage | Charconv printf fallback | Wave 1 G5 | |
| `BOOST_CHARCONV_ASSERT(!continue_rounding)` trips for 80-bit long double bits `40029ffffef39085f800` (about 9.9999995L), general, precision 1 | Charconv `ryu_generic_128.hpp:476` | Wave 1 G5 | located input for the Wave 1 A assert lead |
| `limits<T>::max_chars` too small for general format of ryu types (80-bit 30 vs 40 observed; __float128 43 vs 71) | Charconv `limits.hpp` | Wave 1 G5 | on K-27 a max_chars buffer gets value_too_large (base overran) |
| floff cache combinations disagree (`{compressed, compact}` prints `1.5` precision 0 scientific as `1e+00`, `long` gives `2e+00`; 138778 of 162000 calls differ) | Charconv `floff.hpp` non-default caches | Wave 1 C follow-up | dead code (Charconv instantiates only `main_cache_full` + `extended_cache_long`); identical on base |
| HEAP OVERFLOW: long double `fixed` with precision INT_MAX and a 64-byte buffer (x86-64 80-bit) | Charconv `ryu_generic_128.hpp:503` (`2147483646 + 3` overflow), memset at :508; `get_real_precision<long double>` ignores the precision so the early size check never fires | Wave 1 G5 (K-51 review) | most severe item found in Session 1; same class as K-51 on the ryu path; base and K-51 identical; arm64 binary128 returns value_too_large. Needs its own upstream branch (Matt) |
| `to_chars_printf_impl` `char format[14]` has no room for NUL with `L` and a 10-digit precision (ASan stack-buffer-overflow in snprintf, `1.5L` scientific precision INT_MAX); returns snprintf would-be length as success (`ptr = first + 1006` for precision 1000, 64-byte buffer) | Charconv `fallback_routines.hpp:35`, `:95-102` | Wave 1 G5 | arm64 long double fallback; extends the Wave 1 A printf lead |
| binary128 long double and __float128 hex: every subnormal prints wrong in both signs (`denorm_min` -> `1.0000000000000000000000000001p-16383`) | Charconv `to_chars_hex`: `exponent += 2` before the subnormal test, which never fires for 128-bit types | Wave 1 G5 (K-28 review) | not K-28 (sign bit); verified fix: compute `is_subnormal` before `exponent += 2`; candidate separate branch |
| float16/bfloat16 hex of +-0 prints `1p-15`/`1p-127` and drops the sign | Charconv `to_chars_16_bit_float_impl` has no zero case | Wave 1 G5 | same as Wave 1 B lead |
| `to_chars` hex of zero for float16/bfloat16 writes `1p-15`/`1p-127` | Charconv hex | Wave 1 B | same family as long double hex zero lead |
| `from_chars` of `inf`/`-inf` with `chars_format::hex` returns ptr one short | Charconv parser non-finite path | Wave 1 B | baseline too |
| `parser.hpp` hex handling is dead for float conversions after K-16 (kept for `test_parser.cpp`) | Charconv | Wave 1 B | cleanup candidate |
| libquadmath `strtoflt128` mis-rounds deep binary128 subnormals | libquadmath | Wave 1 B | do not use as an oracle |
| K-15-class overruns with an explicit precision for long double and __float128 | Charconv precision prechecks (`to_chars_float_impl.hpp`, ryu generic) | Wave 1 A (fuzz) | survive K-27: x64 long double scientific/general/fixed 1512/992/926 overruns, __float128 fixed 40, arm64 long double fixed 688, general 144; needs a follow-up branch |
| `to_chars_printf_impl` returns `first + rv` on snprintf truncation (ptr past last) | Charconv | Wave 1 A | long double/__float128 short buffer; ryu failure can fall back to lossy `%Lg` |
| `to_chars_nonfinite` writes `-` before its size check and returns `first`, not `last`, on failure | Charconv (long double 128, __float128, 16-bit) | Wave 1 A | |
| NaN/inf in fixed format without precision print garbage digits | Charconv float, double | Wave 1 A | e.g. `2696539702293474` |
| x64 80-bit long double general prints `1.5L` as "1"; scientific zero via printf `0.000000e+00` | Charconv `generic_to_chars_fixed` | Wave 1 A | precision -1 treated as a precision |
| Hex zero wrong for long double (`0p-16386`), __float128 (`1p-16383`), float16 (`1p-15`) | Charconv hex | Wave 1 A | |
| Long double text with a precision depends on buffer size | Charconv ryu path | Wave 1 A | fuzz mismatches |
| Scientific precision 0: `-1e-99` rejected at size 6 (exact length) | Charconv float/double | Wave 1 A | same on baseline |
| `generic_to_chars_fixed` asserts `!continue_rounding` for some long double fixed with precision | Charconv | Wave 1 A | fuzz ran with -DNDEBUG |
| `total_buffer_length` returns `int`; `1 + real_precision + 2 + num_digits` can overflow with a 2 GiB buffer | Charconv `to_chars_hex`, `to_chars_fixed_impl` | Wave 1 C (K-51) | early `buffer_size < real_precision` return hides it below 2 GiB; K-15/K-27 territory, flagged to reviewer |
| `ryu::generic_to_chars` precision paths not audited for the K-51 overflow | Charconv long double 80/128-bit | Wave 1 C | host long double is double; needs x86-64 or s390x |
| `-Wsign-conversion` in `src/to_chars_float_impl.hpp` near lines 374 and 631 | Charconv library build | Wave 1 C | library sources are not built with the strict flags; pre-existing |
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
| charconv | e869922 | CI floor -O3: g++ 9.4 (x64-2004), g++ 13.3 (arm64), g++ 14.2 (i386), g++-16, Apple clang 21 | c++11 (gnu2a for g++ 9.4 with -Wno-error=maybe-uninitialized), c++20 | `baseline/charconv-e869922-*-O3.txt` (`bin/ci-floor.sh`) | every file: 0 fail; c++11 and gcc9: 44 pass, 4 skipped (`requires-cxx17_hdr_charconv`); c++20: 48 pass |
| charconv | e869922 | g++-16 (host), g++ 14.2 (clion/ubuntu-x64/cpp-env:1.2) | c++23 -O2 | `baseline/charconv-e869922-{gcc16,gcc14x64}-cxx23-O2.txt` | 48 pass (added after the f70fd67 review showed the CI floor had no C++23 configuration) |
| core | 172dba2 | CI floor -O3: g++ 9.4 (x64-2004), g++ 13.3 (arm64), g++ 14.2 (i386), g++-16, Apple clang 21 | c++11, c++20 (c++2a for g++ 9.4) | `baseline/core-172dba2-*-O3.txt` (`bin/ci-floor.sh`, CI_GCC9_GNU=0) | every file: 276 pass, 0 fail, 12 skipped (4 need boost_serialization, 8 need shared or local libs) |
| core | 172dba2 | g++ 9.4 (x64-2004), g++ 5.5 armv7 (`gcc:5`) | c++03 (both), c++11 (g++ 5.5) -O3 | `baseline/core-172dba2-{gcc9-cxx03,gcc5arm32-cxx03,gcc5arm32-cxx11}-O3.txt` | g++ 9.4: 274 pass, 0 fail, 14 skipped. g++ 5.5: 22 (c++03) and 24 (c++11) fail-run, every one `GLIBCXX_3.4.21 not found` (the image loads the system libstdc++ instead of gcc 5's); same set on core-k09 |
| random | 2c337ba | CI floor -O3: same five toolchains | c++14, c++20 (c++2a for g++ 9.4) | `baseline/random-2c337ba-*-O3.txt` (`bin/ci-floor.sh`, CI_GCC9_GNU=0, Boost.Test from `_deps/boost_test`) | every file: 136 pass, 0 fail, 0 skipped. C++11 not run: Boost.Math math_test entries need C++14 |

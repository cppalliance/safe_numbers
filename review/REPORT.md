# Boost.SafeNumbers adversarial review: report

Written by `sn-triage` on 2026-12-14. The detail is in `review/triage/CLUSTERS.md` (one entry per cluster), in `review/regressions/` (one test per cluster plus `JAMFILE_SNIPPET.txt`) and in the verdicts.

**Bottom line.** 83 findings, all validated: 64 CONFIRMED, 17 SPEC-AMBIGUITY, 2 UNINTERESTING, none NOT-REPRODUCED. The 64 confirmed findings come down to 54 defects (clusters): 18 S1, 11 S2, 23 S3, 2 S4. 12 clusters are in Boost.Charconv, Boost.Int128, Boost.Random or Boost.Core. Of the 54 regression tests, 51 fail today in a configuration run here (47 on the host, 4 only in a container). 1 needs cl.exe. 2 check diagnostic text that b2 cannot read, and the compiler output shows both defects.

Paths: `inc/` is `include/boost/safe_numbers/`, `R/` is `review/regressions/`, `V/` is `review/verdicts/`.

---

## 1. Summary

| Severity | Clusters | Confirmed findings | Upstream clusters |
|---|---|---|---|
| S1 | 18 | 24 | K-09 (Core, Int128), K-15, K-16 (Charconv), K-17 (Int128), K-18 (Random) |
| S2 | 11 | 13 | K-27, K-28 (Charconv), K-29 (Int128) |
| S3 | 23 | 25 | K-49, K-50 (Int128), K-51, K-52 (Charconv) |
| S4 | 2 | 2 | none |
| Total | 54 | 64 | 12 |

The validators rated the 64 findings 20 S1, 14 S2, 28 S3 and 2 S4. A cluster takes the highest severity among its members, so four lower-rated findings sit in S1 clusters: L01-F2-02 in K-03, and L03-F4-02, L10-F4-01 and L03-F4-05 in K-02. Triage raised or lowered no severity.

| Cluster | Sev | Defect | Members | Test fails today |
|---|---|---|---|---|
| K-01 | S1 | Bounded to bounded conversion narrows through the target basis before validating | HX-01 | host |
| K-02 | S1 | Conversion operators accept bool, character, floating and `_BitInt` targets; the float range test is UB | L03-F1-03, L06-F3-02, L03-F4-02, L10-F4-01, L03-F4-05 | host |
| K-03 | S1 | `operator>>` assigns the target whether or not extraction succeeded | L06-F3-01, L01-F2-02 | host |
| K-04 | S1 | `operator>>` narrows the 8-bit intermediate with no range check | L01-F1-01 | host |
| K-05 | S1 | `operator>>` minus guard peeks before whitespace is skipped | L01-F1-02 | host |
| K-06 | S1 | `_u128`/`_i128` parse only decimal digits and ignore a partial parse | L03-F1-01 | host |
| K-07 | S1 | `shl<widen>` sends its error set to `BOOST_SAFE_NUMBERS_UNREACHABLE` | L04-F2-03 | host |
| K-08 | S1 | `gcd`/`lcm` call `std::gcd`/`std::lcm` outside their preconditions | L04-F3-01 | host |
| K-09 | S1 | `rotl`/`rotr` negate the `int` count before the unsigned cast (Core, Int128) | L04-F3-02 | host |
| K-10 | S1 | `bit_ceil`/`bit_floor` on `bounded_uint` wrap to 0 or throw inside `noexcept` | L06-F3-03 | host |
| K-11 | S1 | `bounded_float` cross-basis conversion turns a finite value into an infinity | L06-F3-04 | host |
| K-12 | S1 | The `lround` family never checks that the result fits `i64` | L07-F1-01 | host |
| K-13 | S1 | `partial_load`/`partial_store` clamp the count in the caller's size type | L08-F1-03 | host |
| K-14 | S1 | Intel bit-level `is_true_zero` under DAZ: the division classifier reaches `UNREACHABLE` | L12-F1-02 | icpx only |
| K-15 | S1 | Charconv float `to_chars` precheck is too small, so it writes past `last` | L01-F2-03 | host |
| K-16 | S1 | Charconv hex `from_chars` scales by powers of 10 | L01-F2-05 | host |
| K-17 | S1 | Int128 wide `operator>>` narrows each character to `char` | L01-F1-03 | host |
| K-18 | S1 | Boost.Random drops the lower bound for power-of-engine ranges | L02-F1-02, L06-F1-02 | host |
| K-19 | S2 | `from_chars` wrappers assign `value = T{result}` unconditionally | HX-02, L01-F1-06, L01-F2-01 | host |
| K-20 | S2 | `abs_diff`/`div_ceil`/`next_multiple_of` are `noexcept` but throw | L05-F2-05 | host |
| K-21 | S2 | `div_ceil`/`next_multiple_of` hold intermediates as bounded `T` | L06-F3-05 | host |
| K-22 | S2 | Cooked literals: GCC passes tokens of 2^64 or more modulo 2^64 | L03-F1-02 | host (GCC) |
| K-23 | S2 | Windows intrinsic `i64` multiply passes 0 to `on_error` | L05-F1-01 | needs cl.exe |
| K-24 | S2 | `is_true_zero` compares with 0.0, so a DAZ subnormal divisor counts as a zero divisor | L12-F1-01 | host |
| K-25 | S2 | Reading operands through a by-value conversion quiets an sNaN on i686 at `-O0` | L12-F2-01 | i686 only |
| K-26 | S2 | Clang compile-assert link mode leaves an undefined symbol in shared libraries | L05-F2-03 | host (Clang) |
| K-27 | S2 | Charconv float `to_chars` precheck is too large: spurious `value_too_large` | L01-F2-04 | host |
| K-28 | S2 | Charconv hex `to_chars` keeps the sign bit in the exponent | L01-F3-02 | host |
| K-29 | S2 | Int128 `operator>>` reads a whole token and puts the rest back | L02-F2-03 | host |
| K-30 | S3 | A raw `throw` in constant-evaluated branches breaks `-fno-exceptions` | HX-03 | host |
| K-31 | S3 | Safe types are not structural, so they cannot be bounds | L06-F1-01 | host |
| K-32 | S3 | Bounded constructors accept `bool` | L03-F1-05 | host |
| K-33 | S3 | No conversion between two safe integer types | L03-F4-01 | host |
| K-34 | S3 | `numeric_limits` drops `has_denorm`/`has_denorm_loss` from C++23 on | L03-F4-04 | host |
| K-35 | S3 | `byteswap(i128)` calls `boost::core::byteswap` | L02-F1-01 | host |
| K-36 | S3 | `bitswap` on signed types calls the unsigned-only implementation | L02-F1-03 | host |
| K-37 | S3 | `div_ceil` applies `^` to signed safe types | L09-F1-01 | host |
| K-38 | S3 | `shr<widen>` is accepted and routed to `UNREACHABLE` | L04-F2-04 | host |
| K-39 | S3 | `simd.hpp` uses `raw_lanes`, which only the array backend declares | L08-F1-01 | x86-64 GCC 16 only |
| K-40 | S3 | Compile-assert guard on a 128-bit class object is never constant | L02-F2-01, L05-F2-02 | host |
| K-41 | S3 | Compile-assert MIN / -1 guard calls `numeric_limits`, which Clang will not fold | L11-F4-01 | host (Clang) |
| K-42 | S3 | Compile-assert signed `/ %` by zero lacks the handler exemption | L04-F1-03 | host |
| K-43 | S3 | Compile-assert condition guard fires on a violation the domain proves | L06-F2-01 | host |
| K-44 | S3 | Compile-assert fires on operands fixed by a dominating comparison | L05-F2-01 | host |
| K-45 | S3 | Compile-assert fires behind an unfolded 128-bit guard | L02-F2-04 | host |
| K-46 | S3 | Compile-assert fires on the dead arm that GCC 15/16 ASan keeps | L05-F2-04 | host (GCC) |
| K-47 | S3 | Compile-assert depends on GCC's early-inlining budget | L11-F4-02 | host |
| K-48 | S3 | GCC 11 to 13 do not fold the compile-assert condition guards | L11-F4-03 | GCC 13.3 only |
| K-49 | S3 | Int128 `std::format` rejects `L`, dynamic width and `c` | L01-F3-04, L02-F2-02 | host |
| K-50 | S3 | Int128 format width parser overflows `int` | L01-F3-01 | host |
| K-51 | S3 | Charconv `to_chars` precision arithmetic overflows `int` | L01-F3-03 | host |
| K-52 | S3 | Charconv constexpr base 2 `to_chars` forms a pointer before its buffer | L01-F1-04 | host (Clang) |
| K-53 | S4 | Constant-evaluated `/ 0` message differs from the runtime one | L04-F2-01 | manual (text) |
| K-54 | S4 | Clang names only a library line for a caught violation | L11-F4-04 | manual (text) |

"host" means the test fails in gcc-O2 and clang-O2 on this machine. "(GCC)" or "(Clang)" marks the only compiler where it fails, which matches the finding's own scope.

---

## 2. Clusters

Each entry gives the root cause, what is affected, the reproducer, the regression test and where a fix belongs. Membership notes, and the rulings that would change a cluster, are in `CLUSTERS.md`.

### S1

**K-01 Bounded to bounded conversion narrows through the target basis before validating** (HX-01)
- Root cause: `inc/bounded_integers.hpp:197` (`bounded_uint`) and `:789` (`bounded_int`) cast the raw value to the target basis and validate afterwards. `bounded_uint<0, 100000>{65580}` becomes `bounded_uint<0, 255>{44}`.
- Affected: every bounded pair whose target basis is narrower, in all configs, at runtime and in constant evaluation.
- Repro `V/HX-01/min.cpp`; test `R/test_review_K-01_bounded_narrower_basis.cpp`. Its warning build also stops on `-Wconversion` at `:197`, which is the defect line.
- Fix: compare the raw source value with `Min2`/`Max2` before any narrowing cast, in both operators.

**K-02 Conversion operators accept every type `std::is_signed`/`std::is_unsigned` admits; the float range test is UB** (L03-F1-03, L06-F3-02, L03-F4-02, L10-F4-01, L03-F4-05)
- Root cause: `inc/detail/type_traits.hpp:26`, `:29`. The conversion operators (`inc/detail/*_integer_basis.hpp:72-73`, `inc/bounded_integers.hpp:159-161`, `:749-751`) and `valid_signed_bound` (`:302`) use these traits. For `float` the range test evaluates `static_cast<std::int64_t>(FLT_MAX)` (`inc/detail/signed_integer_basis.hpp:423`, `inc/bounded_integers.hpp:759`).
- Affected:
  - `if (u8)`, and `bool`, `char8_t`, `char16_t` and `char32_t` targets.
  - Signed to floating, `char` and `wchar_t` targets.
  - `bounded_int<0.5, 1.5>`, and `_BitInt` targets (Clang).
  - UB on `i64` and 64-bit `bounded_int` to `float`: it throws at clang-O2, traps at `-O1`, and throws with GCC on x86-64.
- Repro `V/L03-F1-03/min.cpp`; test `R/compile_fail_review_K-02_signed_to_float.cpp`.
- Fix: restrict both traits to an allowlist of the standard integer types (no bool, no character types) plus int128. C.CONV.TARGETS.1 makes these targets ill-formed.

**K-03 `operator>>` assigns the target whether or not the extraction succeeded** (L06-F3-01, L01-F2-02)
- Root cause: `inc/iostream.hpp:42-56` always assigns. When the sentry fails, the value comes from an uninitialized temporary. When the text is invalid, it is the 0 that the standard extractor stores, and a bounded type that excludes 0 rejects it with `std::domain_error`.
- Affected: all integer safe and bounded types, in all configs.
- Repro `V/L06-F3-01/min.cpp`, `V/L01-F2-02/min.cpp`; test `R/test_review_K-03_extraction_failure_assigns.cpp`.
- Fix: assign `v` only when `!is.fail()`.

**K-04 `operator>>` narrows the 8-bit intermediate with no range check** (L01-F1-01)
- Root cause: `inc/iostream.hpp:44`, `:50`. `"300"` read into `u8` stores 44 and leaves the stream good.
- Affected: `u8`, `i8`, their policy forms, and bounded types with an 8-bit basis.
- Repro `V/L01-F1-01/min.cpp`; test `R/test_review_K-04_extraction_8bit_range.cpp`.
- Fix: range-check the 32-bit temporary before the cast and report as Q-07 says.

**K-05 `operator>>` minus guard peeks before whitespace is skipped** (L01-F1-02)
- Root cause: `inc/iostream.hpp:34`. `" -5"` read into `u32` stores 4294967291.
- Affected: unsigned safe types and `bounded_uint` with the default `skipws`.
- Repro `V/L01-F1-02/min.cpp`; test `R/test_review_K-05_extraction_negative_after_whitespace.cpp`.
- Fix: skip whitespace (honoring `skipws`) before the peek, or test the sign after extraction.

**K-06 `_u128`/`_i128` parse only decimal digits and ignore a partial parse** (L03-F1-01)
- Root cause: `inc/literals.hpp:68-84` and its `_i128` twin. `0x10_u128` is 0 and `1'000_u128` is 1.
- Affected: both 128-bit literals, at runtime and in constant evaluation.
- Repro `V/L03-F1-01/min.cpp`; test `R/test_review_K-06_u128_literal_tokens.cpp`.
- Fix: handle the prefixes and separators, and treat a parse that stops short of the token as `std::invalid_argument`.

**K-07 `shl<overflow_policy::widen>` sends its error set to `UNREACHABLE`** (L04-F2-03)
- Root cause: `inc/detail/unsigned_integer_basis.hpp:3035-3041` admits `widen`, and the helper's `else` at `:2282` is `BOOST_SAFE_NUMBERS_UNREACHABLE`.
- Affected: `shl<widen>` on `u8` to `u64`. UBSan traps; optimized builds return garbage and fold later tests away.
- Repro `V/L04-F2-03/min.cpp`; test `R/test_review_K-07_shl_widen.cpp`.
- Fix: implement `widen` in `shl_impl` (Q-14). A `static_assert` at the entry point is the minimum.

**K-08 `gcd` and `lcm` call `std::gcd`/`std::lcm` outside their preconditions** (L04-F3-01)
- Root cause: `inc/numeric.hpp:35`, `:53`. A MIN operand is UB even though `gcd(i32{MIN}, i32{6}) == 2` is representable, and `lcm(u32{65536}, u32{65537})` returns 65536.
- Affected: signed 8 to 64 bit types (MIN operand), `lcm` overflow on every width up to 64 bits, and one `u128` row.
- Repro `V/L04-F3-01/min.cpp`; test `R/test_review_K-08_gcd_lcm_preconditions.cpp`.
- Fix: work on magnitudes in the unsigned type, check the `lcm` product, and drop `noexcept`.

**K-09 `rotl`/`rotr` negate the `int` count before the unsigned cast** (L04-F3-02; upstream Core and Int128)
- Root cause: `boost/core/bit.hpp:658`, `:667` and `libs/int128/include/boost/int128/bit.hpp:103`, `:110` compute `static_cast<unsigned>(-s)`, which overflows when `s == INT_MIN`. They are reached from `inc/bit.hpp:143-144` and `:167-168`.
- Affected: every unsigned type. The call is not a constant expression and UBSan reports it.
- Repro `V/L04-F3-02/min.cpp`; test `R/compile_review_K-09_rotl_int_min.cpp`.
- Fix: negate in `unsigned` in Int128 and Core. Core is not one of Matt's three libraries, so `inc/bit.hpp` can also reduce the count before the call.

**K-10 `bit_ceil`/`bit_floor` on `bounded_uint` wrap to 0 or throw inside `noexcept`** (L06-F3-03)
- Root cause: `inc/bit.hpp:57-86` and `:89-97` build the result through the checking constructor inside a `noexcept` function. `boost::core::bit_ceil` wraps to 0, and `bounded_uint<0, 200>` accepts that 0 silently.
- Affected: `bounded_uint` with any basis, at runtime and in constant evaluation.
- Repro `V/L06-F3-03/min.cpp`; test `R/test_review_K-10_bounded_bit_ceil.cpp`.
- Fix: check that the result is representable and inside the domain before constructing it, and drop `noexcept` where the bounded constructor can throw.

**K-11 `bounded_float` cross-basis conversion turns a finite value into an infinity** (L06-F3-04, rows 4 and 5)
- Root cause: `inc/bounded_floats.hpp:136-142` narrows `double` to `float` and relies on the target constructor, which cannot catch the infinity when the target bound is infinite.
- Affected: a `bounded_float` with a `double` basis converted to one with a `float` basis and an infinite bound.
- Repro `V/L06-F3-04/min.cpp`; test `R/test_review_K-11_bounded_float_narrowing.cpp`.
- Fix: test for a finite value becoming infinite before constructing, as `operator OtherBasis` (`:114`) already does.

**K-12 The `lround` family never checks that the result fits `i64`** (L07-F1-01)
- Root cause: `inc/cmath.hpp:250-296`. `lround(f64{0x1p63})` returns `INT64_MAX` on aarch64 and `INT64_MIN` on x86-64, with no error.
- Affected: `lround`, `llround`, `lrint` and `llrint` on `f32` and `f64`.
- Repro `V/L07-F1-01/min.cpp`; test `R/test_review_K-12_lround_out_of_range.cpp`.
- Fix: compare the argument with the representable range, exactly and in the float domain, before calling the standard function.

**K-13 `partial_load`/`partial_store` clamp the count in the caller's size type** (L08-F1-03)
- Root cause: `inc/detail/simd/vec.hpp:750-762` casts `lanes` to `R`. With an 8-bit size type and N = 256 the cast wraps to 0, and all lanes are used.
- Affected: user ranges whose `size()` is an 8-bit type (N >= 256), or whose difference type is 8-bit (N >= 128), on both backends.
- Repro `V/L08-F1-03/min.cpp`; test `R/test_review_K-13_partial_load_narrow_size.cpp` (uses canary storage, so the test itself has no UB).
- Fix: compare in a type that holds both values.

**K-14 Intel bit-level `is_true_zero` under DAZ: the division classifier reaches `UNREACHABLE`** (L12-F1-02)
- Root cause: `inc/detail/float_basis.hpp:474-478` (bit-level test, Intel only) and `:1645`. Multiplication has the same problem at `:1326`.
- Affected: `f32` and `f64` under every policy, on icpx with DAZ set. An icpx `-O2` build starts with DAZ and FTZ on.
- Repro `V/L12-F1-02/min.cpp` (`run-icpx.sh`); test `R/test_review_K-14_daz_zero_over_subnormal.cpp`. It fails under icpx in `intel/oneapi`: a segfault at `-O0`, and the wrong exception at `-O2 -ffp-model=strict`.
- Fix: classify from the computed result as well, so that a NaN from non-NaN operands counts as an invalid operation and no input reaches `UNREACHABLE`.

**K-15 Charconv float `to_chars` precheck is too small, so it writes past `last`** (L01-F2-03; upstream Charconv)
- Root cause:
  - `libs/charconv/src/to_chars_float_impl.hpp:676`, `:766`: hex zero does a 4-byte `memcpy` after a 1-byte test.
  - `libs/charconv/src/to_chars.cpp:334`: the scientific threshold undercounts the exponent.
- Affected: `f32`, `f64`, `bounded_float` and bare floats. 12870 of 100000 `i * 0.1` values overrun a buffer that is one byte short.
- Repro `V/L01-F2-03/min.cpp`; test `R/test_review_K-15_float_to_chars_overrun.cpp` (canary buffer).
- Fix: in Charconv, test the remaining length before every write.

**K-16 Charconv hex `from_chars` scales by powers of 10** (L01-F2-05; upstream Charconv)
- Root cause: `libs/charconv/src/from_chars_float_impl.hpp:83-92`. `1.8p+0` reads as 2.4.
- Affected: `from_chars(..., chars_format::hex)` on every float type.
- Repro `V/L01-F2-05/min.cpp`; test `R/test_review_K-16_hex_from_chars.cpp`.
- Fix: send hex input to a power-of-2 conversion.

**K-17 Int128 wide `operator>>` narrows each character to `char`** (L01-F1-03; upstream Int128)
- Root cause: `libs/int128/include/boost/int128/iostream.hpp:64-67`. The Cyrillic letters U+0431 to U+0433 read as 123.
- Affected: `u128` and `i128` with `wchar_t`, `char16_t` and `char32_t` streams.
- Repro `V/L01-F1-03/min.cpp`; test `R/test_review_K-17_wide_extraction_128.cpp`.
- Fix: reject characters that do not narrow losslessly before the copy.

**K-18 Boost.Random drops the lower bound for power-of-engine ranges** (L02-F1-02, L06-F1-02; upstream Random)
- Root cause: `libs/random/include/boost/random/uniform_int_distribution.hpp:120-124` returns `result` without adding `min_value`.
- Affected:
  - `uniform_int_distribution` on `u128` and `i128` with `mt19937`, for ranges of 2^64 or 2^96 values.
  - Bounded types: draws fall outside the range, or every draw throws `std::domain_error`.
- Repro `V/L02-F1-02/min.cpp`, `V/L06-F1-02/min.cpp`; test `R/test_review_K-18_uniform_int_power_range.cpp`.
- Fix: add `min_value` on that return.

### S2

**K-19 `from_chars` wrappers assign `value = T{result}` unconditionally** (HX-02, L01-F1-06, L01-F2-01)
- Root cause: `inc/charconv.hpp:28`, `:49`. A failed parse zeroes the caller's value, and bounded targets throw instead of reporting through `ec`.
- Affected: integer and float `from_chars` on every type. The existing tests `test/test_unsigned_bounded_charconv.cpp:322-370` and `test/test_signed_bounded_charconv.cpp:342-406` assert today's throw.
- Repro `V/HX-02/min.cpp`, `V/L01-F1-06/min.cpp`, `V/L01-F2-01/min.cpp`; test `R/test_review_K-19_from_chars_failure.cpp`.
- Fix: assign only when `r.ec == std::errc{}`, and map a parsed value outside a bounded domain to `result_out_of_range`.

**K-20 `abs_diff`/`div_ceil`/`next_multiple_of` are `noexcept` but throw** (L05-F2-05; cross reference L06-F3-05, L06-F3-03)
- Root cause: `inc/integer_utilities.hpp:167`, `:173`, `:198`.
- Affected: all integer types and policy forms. Errors end in `std::terminate`.
- Repro `V/L05-F2-05/min.cpp`; test `R/test_review_K-20_utilities_noexcept.cpp`.
- Fix: drop the `noexcept` (Q-11).

**K-21 `div_ceil`/`next_multiple_of` hold intermediates as bounded `T`** (L06-F3-05)
- Root cause: `inc/integer_utilities.hpp:184-185`, `:193`. With `Min >= 1`, no call returns.
- Affected: `bounded_uint<Min, Max>` with `Min >= 1`, including the docs' own `bounded_uint<1, 31>`.
- Repro `V/L06-F3-05/min.cpp`; test `R/compile_review_K-21_bounded_div_ceil.cpp`.
- Fix: compute on the underlying values and construct `T` once.

**K-22 Cooked literals: GCC passes tokens of 2^64 or more modulo 2^64** (L03-F1-02)
- Root cause: `inc/literals.hpp:28-66` and the signed operators take `unsigned long long`.
- Affected: `_u8` to `_u64` and `_i8` to `_i64` on GCC. Clang rejects the token.
- Repro `V/L03-F1-02/min.cpp`; test `R/compile_fail_review_K-22_literal_beyond_u64.cpp`.
- Fix: use raw or template literal operators that see the token text.

**K-23 Windows intrinsic `i64` multiply passes 0 to `on_error`** (L05-F1-01; needs-msvc-confirmation)
- Root cause: `inc/detail/signed_integer_basis.hpp:1676-1725`.
- Affected: `basic_i64<H>` on cl.exe x64 and x86. It was shown only by forcing the branch on GCC and Clang.
- Repro `V/L05-F1-01/min.cpp`; test `R/test_review_K-23_handler_i64_mul_wrap.cpp`, which passes on GCC and Clang by construction.
- Fix: pass the low 64 bits of the product as the fallback.

**K-24 `is_true_zero` compares with 0.0, so a DAZ subnormal divisor counts as a zero divisor** (L12-F1-01)
- Root cause: `inc/detail/float_basis.hpp:480`.
- Affected: `f32` and `f64` division in DAZ-only mode (x86 MXCSR.DAZ, aarch64 FPCR.FIZ).
- Repro `V/L12-F1-01/min.cpp`; test `R/test_review_K-24_daz_subnormal_divisor.cpp`, which skips where no DAZ-only mode exists.
- Fix: use a bit-pattern test in the non-Intel branch. After that, K-14's classifier fix is needed on every compiler.

**K-25 Reading operands through a by-value conversion quiets an sNaN on i686 at `-O0`** (L12-F2-01)
- Root cause: `inc/detail/float_basis.hpp:843-844`, and the operand reads of the other operators.
- Affected: `f32` and `f64` on i686 with SSE2 math at `-O0` (GCC 14, Clang 19).
- Repro `V/L12-F2-01/min.cpp`; test `R/test_review_K-25_snan_operand_i686.cpp`. It fails in `clion/alpine-i386` at `-O0` and passes at `-O2`.
- Fix: read `basis_` directly inside the operators.

**K-26 Clang compile-assert link mode leaves an undefined symbol in shared libraries** (L05-F2-03)
- Root cause: `inc/detail/compile_assert.hpp:128-141` declares an `error` function and never defines it.
- Affected: Clang 18 to 23 with the macro, for operations inside `try` blocks, with the Linux default `-shared`.
- Repro `V/L05-F2-03/min.cpp`; test `R/compile_fail_review_K-26_clang_try_block_assert.cpp`.
- Fix: make Clang report at compile time in every shape, or do not emit a check that only the linker can catch.

**K-27 Charconv float `to_chars` precheck is too large** (L01-F2-04; upstream Charconv)
- Root cause: `libs/charconv/src/to_chars_float_impl.hpp:550-555`, `include/boost/charconv/detail/buffer_sizing.hpp:22-35`, `libs/charconv/src/to_chars.cpp:334-338`, `to_chars_float_impl.hpp:252-263`.
- Affected: shortest-form `to_chars` (no precision). Printing `f64{1.0}` as "1" needs a 17-byte buffer.
- Repro `V/L01-F2-04/min.cpp`; test `R/test_review_K-27_float_to_chars_exact_fit.cpp`.
- Fix: compute the shortest output first, then compare its length with the buffer.

**K-28 Charconv hex `to_chars` keeps the sign bit in the exponent** (L01-F3-02; upstream Charconv)
- Root cause: `libs/charconv/src/to_chars_float_impl.hpp:227-230`, `:366`. Every negative subnormal prints as another number.
- Affected: hex `to_chars` of negative subnormal floats.
- Repro `V/L01-F3-02/min.cpp`; test `R/test_review_K-28_hex_to_chars_negative_subnormal.cpp`.
- Fix: mask the exponent field after the shift.

**K-29 Int128 `operator>>` reads a whole token and puts the rest back** (L02-F2-03; upstream Int128)
- Root cause: `libs/int128/include/boost/int128/iostream.hpp:51`, `:123-126`. When the putback area is short, badbit is set in the middle of valid input.
- Affected: `u128` and `i128` read from FIFOs (both standard libraries), from regular files (libc++), or from any streambuf with a short putback area.
- Repro `V/L02-F2-03/min.cpp`; test `R/test_review_K-29_extraction_128_putback.cpp` (one-character streambuf).
- Fix: read one character at a time and stop at the first non-digit, as `num_get` does.

### S3

| Cluster | Root cause | Affected | Repro / test | Fix belongs |
|---|---|---|---|---|
| K-30 | Raw `throw` in constexpr branches, e.g. `inc/detail/unsigned_integer_basis.hpp:631`, `:639`, `:864`; `inc/detail/signed_integer_basis.hpp:628`, `:636`, `:2099` | every arithmetic operator with `-fno-exceptions` | `V/HX-03/min.cpp`; `R/compile_review_K-30_no_exceptions.cpp` | when exceptions are off, a construct that is ill-formed only when evaluated |
| K-31 | Private `basis_`, `inc/detail/*_integer_basis.hpp:55-57` | safe types as bounds (Q-15) | `V/L06-F1-01/min.cpp`; `R/compile_review_K-31_safe_type_bounds.cpp` | make the basis types structural |
| K-32 | `underlying_type` constructor, `inc/bounded_integers.hpp:157`, `:747` | `bounded_uint`/`bounded_int` built from `bool` | `V/L03-F1-05/min.cpp`; `R/compile_fail_review_K-32_bounded_from_bool.cpp` | mirror the basis types' `bool` rejection |
| K-33 | No safe to safe conversion, `inc/detail/*_integer_basis.hpp:63`, `:72-75` | every safe pair, both signednesses (C.CONV.SAFE2SAFE.1 (a) to (c), D-03) | `V/L03-F4-01/min.cpp`; `R/compile_review_K-33_safe_to_safe_cast.cpp` | explicit checked conversions between safe types |
| K-34 | C++23 guard, `inc/limits.hpp:37-40` and its copies | `numeric_limits` of every safe type, C++23 and later | `V/L03-F4-04/min.cpp`; `R/compile_review_K-34_limits_has_denorm_cxx23.cpp` | keep the members and silence the deprecation warning |
| K-35 | `inc/bit.hpp:343-344` into `boost/core/bit.hpp:927` | `byteswap`, `to_be`, `from_be`, `*_be_bytes` on `i128` | `V/L02-F1-01/min.cpp`; `R/compile_review_K-35_i128_byteswap.cpp` | route `i128` through `boost::int128::byteswap` |
| K-36 | `inc/bit.hpp:424` calls the unsigned-only `bitswap_impl` (`:389`) | `bitswap` on every signed type | `V/L02-F1-03/min.cpp`; `R/compile_review_K-36_signed_bitswap.cpp` | convert to unsigned and back |
| K-37 | `inc/integer_utilities.hpp:189` uses `^` on `T` | `div_ceil` and `next_multiple_of` on signed types | `V/L09-F1-01/min.cpp`; `R/compile_review_K-37_signed_div_ceil.cpp` | compare signs on the underlying values |
| K-38 | `inc/detail/unsigned_integer_basis.hpp:3043-3049`, helper at `:2408` | `shr<widen>` compiles, but Q-14 says it must not | `V/L04-F2-04/min.cpp`; `R/compile_fail_review_K-38_shr_widen.cpp` | a `static_assert` on `shr` that rejects `widen` |
| K-39 | `inc/detail/simd/signed_ops.hpp:78`; `raw_lanes` is declared only at `array_backend.hpp:62` | std::simd backend (GCC 16, C++26, x86-64) | `V/L08-F1-01/min.cpp`; `R/compile_review_K-39_std_simd_backend.cpp` | a backend-neutral accessor, or a std::simd declaration |
| K-40 | Guards on int128 objects: `inc/detail/unsigned_integer_basis.hpp:696`, `:718`, `:1749`, `:1804`, `:1933`, `:1988`; `inc/detail/signed_integer_basis.hpp:2229`, `:2234`, `:2359`, `:2524`, `:2529`, `:2658`; `inc/integer_utilities.hpp:180` | constant violations on `u128`/`i128` are never diagnosed | `V/L02-F2-01/min.cpp`, `V/L05-F2-02/min.cpp`; `R/compile_fail_review_K-40_ca_u128_div_by_zero.cpp` | guard on a precomputed `bool` or on the two words |
| K-41 | `inc/detail/signed_integer_basis.hpp:2234`, `:2529` (guard from `compile_assert.hpp:123`) | MIN / -1 is never diagnosed on Clang | `V/L11-F4-01/min.cpp`; `R/compile_fail_review_K-41_ca_clang_min_div.cpp` | name the operands, as `:2229` does |
| K-42 | `inc/detail/signed_integer_basis.hpp:2229`, `:2524` lack `!is_user_handler_v` (unsigned has it at `:1747`, `:1931`) | signed handler types with `/ %` by a constant zero | `V/L04-F1-03/min.cpp`; `R/test_review_K-42_ca_handler_signed_division.cpp` | add the handler guard |
| K-43 | Guards on the condition only, e.g. `inc/detail/unsigned_integer_basis.hpp:2257`, `:2383`, `:1225`, `:1560`; `inc/detail/signed_integer_basis.hpp:738` | runtime shift counts that a bounded domain proves out of range | `V/L06-F2-01/min.cpp`; `R/test_review_K-43_ca_bounded_shift_count.cpp` | guard on the operands (the form at `:696`) |
| K-44 | The `inc/detail/compile_assert.hpp:128-141` mechanism | operands fixed by a dominating `if (den == 0)` | `V/L05-F2-01/min.cpp`; `R/test_review_K-44_ca_dominating_comparison.cpp` | the docs (:15, :91, :98) or the mechanism; naming the operands does not help |
| K-45 | Same mechanism, at `inc/detail/signed_integer_basis.hpp:1960` | `i128` multiply behind an unfolded `a <= max / b` guard | `V/L02-F2-04/min.cpp`; `R/test_review_K-45_ca_unfolded_128bit_guard.cpp` | the docs: say that an unfolded guard does not protect the operation |
| K-46 | `inc/integer_utilities.hpp:169` under GCC 15/16 ASan | `abs_diff` and guarded constants with `-fsanitize=address` | `V/L05-F2-04/min.cpp`; `R/test_review_K-46_ca_asan_abs_diff.cpp` | disable the checks under sanitizers, or document it |
| K-47 | Checks on helper parameters, e.g. `inc/detail/unsigned_integer_basis.hpp:1749` | two or more violations in one function at GCC `-O2`/`-O3` | `V/L11-F4-02/min.cpp`; `R/compile_fail_review_K-47_ca_two_violations.cpp` | the docs, or force-inline the helpers when the macro is on |
| K-48 | Guards on the condition at `inc/detail/signed_integer_basis.hpp:738`, `:760`, `:1367`, `:1389`, `:1960`, `:1982`; `inc/detail/unsigned_integer_basis.hpp:1225`, `:1245`, `:1560`, `:1580` | GCC 11, 12 and 13.3 miss signed `+ -` (and more) | `V/L11-F4-03/min.cpp`; `R/compile_fail_review_K-48_ca_signed_add_overflow.cpp` | pass the operands (this also fixes K-43) |
| K-49 | `libs/int128/include/boost/int128/format.hpp:157-188` (`:186`) | `{:L}`, `{:{}}` and `{:c}` on `u128`/`i128` | `V/L02-F2-02/min.cpp`, `V/L01-F3-04/min.cpp`; `R/test_review_K-49_format_128_specs.cpp` | accept the standard integer specs in Int128 |
| K-50 | `libs/int128/include/boost/int128/format.hpp:60`, `:151-155` | widths of 2^31 or more | `V/L01-F3-01/min.cpp`; `R/test_review_K-50_format_width_overflow.cpp` | bound the width and throw `format_error` |
| K-51 | `libs/charconv/include/boost/charconv/detail/dragonbox/floff.hpp:1530` (also `:1538`, `:1556`, `:1560`, `:1623`) | precision near `INT_MAX` with buffers of 2 GiB or more | `V/L01-F3-03/min.cpp`; `R/test_review_K-51_to_chars_huge_precision.cpp` | do the length arithmetic in a type wide enough for the output |
| K-52 | `include/boost/charconv/detail/to_chars_integer_impl.hpp:384-394` | constexpr base 2 `to_chars` with the top bit set, on Clang | `V/L01-F1-04/min.cpp`; `R/compile_review_K-52_constexpr_to_chars_base2.cpp` | size the buffer N + 1, or index instead of forming the pointer |

### S4

| Cluster | Root cause | Affected | Repro / test | Fix belongs |
|---|---|---|---|---|
| K-53 | `inc/detail/unsigned_integer_basis.hpp:1878` (and the modulo twin), against `div_by_zero_msg` at `:305-357` | the text of constexpr `/ 0` and `% 0`: "Unsigned division by zero" | `V/L04-F2-01/min.cpp`; `R/compile_fail_review_K-53_constexpr_div_message.cpp` (check the text by hand) | use `div_by_zero_msg<BasisType>()` |
| K-54 | `inc/detail/compile_assert.hpp:128-141`; Clang reports only the helper's line | Clang 21 and 23 with the macro | `V/L11-F4-04/min.cpp`; `R/compile_fail_review_K-54_clang_call_site.cpp` (check the text by hand) | qualify compile_time_checks.adoc:77 and :90 for Clang |

---

## 3. Spec questions and discrepancies still open

### 3.1 Rulings that would move a confirmed cluster

Each verdict names the ruling that would change it. Grouped by ruling:

| Ruling for Matt | Clusters | Effect if ruled that way |
|---|---|---|
| "Best-effort" (compile_time_checks.adoc:85) covers whole widths, inlining decisions and old GCC | K-40, K-41, K-47, K-48 | each becomes doc S4; the table rows and :89, :92, :96-97 need qualifying |
| "Constant" means "proved by the optimizer at the operation", and unexecuted operations may be diagnosed | K-43, K-44, K-45, K-46 | doc S4 against :15, :25, :91, :98 |
| `-fno-exceptions` is not supported | K-30 | doc S4 against `examples/strict_arithmetic.cpp:36` |
| A shared library linked with undefined symbols does not count as "building" | K-26 | S3 plus a doc gap |
| bit.adoc:44's precondition also applies to `bounded_uint` | K-10 | the returned-0 rows become INTENDED; S2 |
| An infinite `bounded_float` bound opts in to infinities from any source | K-11 | doc S4 |
| iostream.adoc:78 overrides Q-07 for `u8` | K-04 | the `u8` rows become INTENDED; the `i8` and bounded rows stay S1 |
| An exhausted stream is not "input that is not a number" | K-03 | the L06-F3-01 rows reopen |
| Signed `gcd`/`lcm` are unsupported (numeric.adoc:14 lists unsigned only) | K-08 | the MIN rows drop; the `lcm` and `u128` rows stay S1 |
| The `rotl`/`rotr` count has an implied `s > INT_MIN` | K-09 | doc S4 |
| Wide streams are unsupported for `operator>>` | K-17 | SPEC-AMBIGUITY or api |
| Charconv delegation (charconv.adoc:189) is the whole float text contract | K-15, K-16, K-27, K-28 | upstream reports only; doc S4 for safe_numbers |
| GCC's default warning on oversized tokens counts as detection | K-22 | S3 |
| `_BitInt` targets are intended | K-02 (the L03-F4-05 row) | that row rises to S1 soundness |
| The constant-evaluated message text is deliberate | K-53 | INTENDED |
| simd.adoc:340's x87 note covers every 32-bit x86 build | K-25 | doc S4 |
| verification.adoc:111 (DAZ) is meant for Intel only | K-24 | doc S4 |
| Q-06 is narrowed to `ec` and `ptr` | K-19 | doc S4; the float underflow rows also depend on the Q-06 residual |

### 3.2 SPEC-AMBIGUITY findings (17, merged into 15 questions)

1. **Leading `+` into `u128`/`i128`** (L01-F2-06). Boost.Int128 documents that it rejects `+`, while `u8` to `u64` accept it, so `std::showpos` output does not read back. Must 128-bit extraction accept `+`?
2. **Brace construction of `u128`/`i128` from negative or fractional constants** (L02-F1-04). `u128{-1}` and `u128{3.9}` compile. The Q-04 premise "ill-formed by the narrowing rule" is false for the 128-bit types. Is rejection required?
3. **Clang on Linux aarch64 with libgcc, and s390x** (L02-F3-01). An `i128` multiply needs `__muloti4`, which does not link with Clang 18, and s390x does not compile. Are these supported?
4. **The `bounded_float` constructor rule** (L03-F1-04). It is constructible from `double`, `long double`, integers and `bool`, with rounding in the call. Which rule governs?
5. **`from_*_bytes` argument forms** (L03-F4-03). Only `std::span<const std::byte, N>` is accepted, so `from_be_bytes<T>(to_be_bytes(x))` does not compile. Should `std::array` and mutable spans work?
6. **Non-throwing float policies in constant evaluation** (L04-F1-02). Handler, `overflowing_*` and `sat_` floats are not constant expressions when the IEEE result is non-finite. Should they be?
7. **Float literals rounded twice** (L07-F1-02, together with the `1_f32` question in the L03-F4 log). Must `X_f64 == f64{X}` hold?
8. **FP status flags** (L07-F2-01). `isinf`, `isfinite` and `isnormal` raise `FE_INVALID` for a NaN, where `std::` does not. Are status flags in the contract?
9. **`pow` at the `f32` overflow frontier** (L07-F2-02). Constant evaluation gives `FLT_MAX` and the runtime call throws, because the platform's `powf` returns inf. Does the Q-13 tolerance or the error rule apply?
10. **Mixed-flag SIMD builds** (L08-F3-01). `vec<T, N>` has one mangled name but a different layout per backend and ISA flags, so translation units built with mixed flags link and then misbehave. Is this in the contract?
11. **Implicitly convertible operands** (L08-F3-02 for `vec` comparisons, L10-F4-02 for scalar compound assignment). `std::reference_wrapper` and similar types work with the binary operators but not here. Must they compile?
12. **Utilities and handler types** (L09-F1-02, L09-F1-03). Is `div_ceil` one "operation" for the handler? Today `div_ceil(10, 0)` returns 11 after two `on_error` calls. And does the handler exemption cover its compile-time check (C.CA.DIAG.1 (e) against C.CA.EXEMPT.1)?
13. **Random Distribution requirements** (L10-F4-03). The distribution has no `result_type`, `input_type` or `param_type::distribution_type`, so `boost::random::variate_generator` does not compile. Must it meet the requirements?
14. **`<windows.h>` `min`/`max` macros** (L10-F4-04; needs-msvc-confirmation). The headers do not compile after function-like `min`/`max` macros, while the Boost dependencies do. Must they?
15. **Compiler-lowered SIMD float lanes** (L12-F2-02, together with the UNINTERESTING L08-F1-02). ARMv7 NEON flushes subnormals, and Apple Clang 21 folds `select`/`min`/`max` to the wrong signed zero; plain `float` code does the same. Is the lane rule binding against compiler lowering?

### 3.3 Residuals of answered questions, and premises found false

- **The Q-06 premise is false.** "No test pins either option" is wrong: `test/test_unsigned_bounded_charconv.cpp:322-370` and `test/test_signed_bounded_charconv.cpp:342-406` assert the throw that K-19 calls a bug. Still open: for a float `result_out_of_range`, Charconv deliberately stores +/-0 or +/-HUGE_VAL. Is that wanted? (This affects the L01-F1-06 underflow rows.)
- **The Q-04 premise is false** for `u128`/`i128` (see 3.2 item 2).
- **Q-11:** the exception type of utility errors (the regression tests accept any `std::exception`); `next_multiple_of` with a negative `b`, where the page's two definitions disagree.
- **Q-12:** how `gcd`, `lcm`, the `lround` family and bounded `bit_ceil`/`bit_floor` report errors: the exception type, the policy forms, and the documented `noexcept`.
- **Q-14:** for `shl<widen>`, the result type, the error condition, the response when the wider type overflows, whether the Q-01 formula applies, `noexcept`, the 128-bit types, and whether a named `widening_shl` is wanted.
- **Q-15:** policy forms as bounds, a safe bound mixed with a builtin bound, and character types as bounds.
- **Q-17:** how `sat_`, `strict_` and handler types respond to a checked narrowing; `f32` with `f64`; conversions between policy forms; builtin targets of the other signedness.
- **Q-19:** what each policy means for a bounded type (a recorded gap).

### 3.4 Discrepancies (`spec/DISCREPANCIES.md`)

These are now clusters and are no longer open as discrepancies:

- D-03 is K-33; D-04 is K-02; D-07 is K-19.
- D-08 is K-03, K-04 and K-05; D-09 is K-06; D-11 is K-31.
- D-12 is K-02 (L10-F4-01), K-32 and 3.2 item 4.
- D-14 is K-07 and K-38; D-15 is K-20; D-16 is K-37.
- D-18 is K-24 and K-14; D-22 is K-12; D-23 is K-08; D-24 is K-10.
- D-26 is K-53; its cmath half is the UNINTERESTING L04-F2-02.

The answers resolved D-01, D-05 and D-25, and nothing is left of them.

Still open, doc only (S4 at most):

| Id | What to fix |
|---|---|
| D-02 | The synopsis shows `= delete` for `bool` construction; the code uses a `static_assert` |
| D-06 | The `numeric_limits` tables disagree with delegation to the basis type (the code is right, Q-16) |
| D-10 | The `bounded_uint` page implies a default constructor (Q-18: there is none) |
| D-13 | The `bounded_uint` page gives other exception types than the code (Q-10) |
| D-17 | `ipow` is documented both as `noexcept` and as throwing (`noexcept(ipow(...))` is false everywhere) |
| D-19 | The docs do not say that float checks vanish under finite-math (Q-02: out of contract) |
| D-20 | cmath.adoc:73 promises `constexpr` where Clang has none (Q-13) |
| D-21 | cmath wrappers on `sat_`/handler floats always throw, and the page does not say so (Q-20) |
| D-27 | The docs show outdated runtime messages (also the bounded message at `examples.adoc:100`, L06-F2) |
| D-28 | Pages list only unsigned types where signed types are admitted (`gcd`, `lcm`, `midpoint`, `byteswap`) |
| D-29 | `bounded_float` availability differs between the page and the configuration macro |
| D-30 | Small doc inconsistencies |
| D-31 | `test/theorems/floats.why` cites stale header line numbers |
| D-32 | `std::format` works only with narrow format strings |

### 3.5 Hunter spec questions not filed

- `requires { os << vec; }` is a hard error rather than false (L08-F3 H12). Does Q-09 extend to stream insertion?
- `ilog2(0)`, `ilog10(0)` and `ilog(n, base < 2)` throw even on `strict_` types, which otherwise exit, and on handler types, which otherwise call `on_error` (L09-F1).
- `remove_trailing_zeros(T)` returns the builtin type rather than `T`. `ipow` on a value-returning handler mixes handler results with later products (L09-F1).
- What happens when a `strict` failure occurs while the process is already exiting (L05-F1 H13)?
- Class types that convert to `bool` (`std::vector<bool>::reference`, `std::atomic<bool>`) get past the `bool` rejection (L10-F4, L03-F4).

---

## 4. Coverage map

### 4.1 Gaps that cut across lanes

1. **MSVC never ran.** These were only read, never run:
   - the Windows intrinsic branches (`_umul128`, `__umulh`, `_addcarry_*`, `_udiv128`, the i64 quotient tests);
   - the MSVC compile-assert mode and `__assume`;
   - the SIMD `msvc_arm64_workarounds`.

   K-23 rests on a forced branch. Named by L02-F1, L02-F2, L04-F1, L05-F1, L08-F1, L08-F3, L12-F1 and L12-F2.
2. **Targets outside the harness.**
   - This host has no `-m32`, x87 or std::simd harness config.
   - x86-64, i386, s390x, ppc64le and arm32 ran only as ad hoc Docker builds, mostly GCC at `-O2` without sanitizers.
   - The std::simd backend ran only under emulation, and only with `-Wno-template-body` (because of K-39). AVX-512 never ran at runtime.
   - Four confirmed clusters (K-14, K-25, K-39, K-48) show up only in those containers.
3. **Module and device builds were never compiled.**
   - `modules/safe_numbers.cxx` was never built, and the bounded, limits, charconv and random headers have no `BOOST_SAFE_NUMBERS_EXPORT` (L06-F2).
   - CUDA/SYCL (lane L13) were skipped. By reading the code, the device bounded constructor stores the rejected value after `report_device_error` (L06-F3, L06-F1). That would be an S1 admission path.
4. **Little fuzzing outside integer operations.**
   - There is no fuzz target for iostream, format, literals, byte conversions, bounded arithmetic or the compile-time checks.
   - The evidence against compile-assert false positives is 22 hand-written path programs.
   - The library's 322 tests were never built with the macro (L11-F4).
5. **Sanitizer blind spots.**
   - `gcc-ubsan` and `clang-ubsan` link an unsanitized Charconv. UB inside Charconv shows up only under `clang-fuzz`, and that build's Charconv uses recoverable UBSan, so its logs must be grepped.
   - There was no MemorySanitizer. Uninitialized reads, the class of K-03, are visible only through constant evaluation.

### 4.2 Per lane

**L01 text I/O (L01-F1, -F2, -F3).**
- Ruled out:
  - integer `to_chars`/`from_chars` round trips and the overflow frontier (11.8M checks, including leading zeros, case and trailing text);
  - constexpr integer charconv apart from K-52, and out-of-bounds access in integer charconv;
  - the 128-bit text paths for memory safety (fuzzed);
  - `operator<<` under manipulators; 8 to 64 bit `std::format`/{fmt} values; `{:c}` on 8 to 64 bit;
  - decimal float `from_chars` errors and empty ranges; there is no second float write-past site.
- Not reached:
  - float value fidelity beyond comparison with libstdc++ on GCC;
  - locales (imbued grouping, `{:L}` with a real locale);
  - `char8_t`/`char16_t`/`char32_t` streams, `std::print` and wide `std::format`;
  - {fmt} beyond header-only GCC, Charconv's `long double` paths, and bases outside 2 to 36.

**L02 128-bit (L02-F1, -F2, -F3).**
- Ruled out:
  - about 214M oracle cases per config on the 128-bit operators;
  - conversions with builtin types, and the portable no-`__int128` path (through the macro);
  - x86-64, s390x and i386 value sweeps (Docker, `-O2`);
  - constant evaluation against runtime; error kinds, messages and `noexcept`;
  - UBSan on x86-64; `widening_*` into 128 bits; the handler and strict forms.
- Not reached:
  - the MSVC 128-bit paths;
  - sanitized runs off x86-64, and MemorySanitizer;
  - `shl<widen>`/`shr<widen>` on `u128` (unsettled);
  - L02-F3-01 with more than one Clang version; riscv64 and loongarch64.

**L03 conversions and literals (L03-F1, -F4).**
- Ruled out:
  - the `sizeof`-gated scalar narrowing, and bounded to builtin narrowing;
  - byte conversion values, and constexpr literals and conversions;
  - bounded conversions to a same-width or wider basis, and `numeric_limits` values;
  - accept/reject parity under C++26, and header self-sufficiency;
  - 920,000 decimal tokens for the 128-bit literals.
- Not reached:
  - `_BitInt` beyond widths 7 and 17;
  - 128-bit `long double` literals, and MSVC;
  - the values of safe to safe conversions (none compile, K-33);
  - fuzz targets for literals and byte conversions.

**L04 constant evaluation vs runtime (L04-F1, -F2, -F3).**
- Ruled out:
  - `*_no_intrin_*` against the builtins for every width and policy, on the host and in x86-64 and i386 containers;
  - missed errors in constant evaluation;
  - bit, utility and numeric functions; cmath error outcomes on GCC; handler types (including throwing and non-constexpr handlers);
  - bounded types on GCC and Clang, including 128-bit bases and `bounded_float`;
  - forms on the SIMD array backend, and the strong exception guarantee;
  - the 12 float `UNREACHABLE` sites in the default environment;
  - delegations to `ldexp`, `scalbn` and `fma`.
- Not reached:
  - the std::simd constexpr fork, and the MSVC forks;
  - SIMD `reduce_*_index`, the mask operators, and native lane counts;
  - Clang's cmath (it has no constexpr cmath);
  - the constexpr diagnostic text of the `THROW_EXCEPTION` forms.

**L05 signed and the policy matrix (L05-F1, -F2).**
- Ruled out:
  - named functions follow their own policy; handler fallbacks and call counts are right;
  - `strict` exits, and `sat_` behaves above 16 bits;
  - autovectorized loops, the `noexcept` matrix and the amalgamated header;
  - narrowing on policy forms;
  - build modes (`-ftrapv`, `-fwrapv`, LTO, hardening, `-fno-rtti`) and every admissible handler shape.
- Not reached:
  - cl.exe;
  - the 32 to 128 bit messages, which L12-F2 H3 later swept on GCC;
  - the module, CUDA and SYCL builds.

**L06 bounded types (L06-F1, -F2, -F3).**
- Ruled out:
  - every admission path to an out-of-domain object, so the PLAN's "deleted check" demonstration could not be built;
  - arithmetic over 423 bound shapes (18.8M cases per config, `-O0` to `-O3`, UBSan);
  - 128-bit bases (9M random cases), and construction and conversion;
  - the `bounded_float` invariants;
  - basis selection at the width frontiers; multi-TU links; the doc examples.
- Not reached:
  - device paths (see 4.1) and the module route;
  - generated bound shapes for 128-bit bases;
  - a Clang template-parameter-object alignment effect on x86-64 (seen on arm64 in H16);
  - random engines beyond four.

**L07 floating point (L07-F1, -F2).**
- Ruled out:
  - `+ - * /` against bare IEEE for every policy;
  - the cmath value wrappers against `std::`, and the integer-returning functions in range;
  - contraction differences (as Q-03 allows), and bit-pattern preservation;
  - `sat_f` against `overflowing_*`, and float `noexcept`;
  - the `bounded_float` exception table, and containment of `-Wfloat-equal`.
- Not reached:
  - Intel, MSVC and native x87;
  - `long double` literal formats other than binary64 and x87;
  - cmath on a non-Apple libm and on 32-bit targets;
  - the status flags of the `sat_` and handler operators.

**L08 SIMD (L08-F1, -F3).**
- Ruled out:
  - about 1.5G lane-against-scalar cases, across every policy form and operation family;
  - std::simd at runtime with SSE2, AVX and AVX2 (emulated);
  - vector `noexcept`, large N, sanitizer runs, the strong guarantee, and division traps on x86-64.
- Not reached:
  - AVX-512 at runtime, and the array backend on x86-64;
  - the MSVC arm64 workarounds, `-m32` and x87;
  - 16-bit size types for K-13, which need N >= 65536.

**L09 shifts, bit, utilities, numeric (L09-F1).**
- Ruled out:
  - shifts on 32 to 128 bits around the error set, in every policy form;
  - bit, utility and numeric values on 8 to 64 bits;
  - rejected forms, and the call-site policy of `shl`/`shr`;
  - SIMD shift lanes, and the `remove_trailing_zeros` and `num_digits` constants.
- Not reached:
  - the `u64` unary utilities exhaustively;
  - 32 and 64 bit `ipow` errors beyond the frontier bases;
  - the MSVC, CUDA and SYCL branches of `bit.hpp`.

**L10 type system and API bypass (L10-F4).**
- Ruled out:
  - mixed width, sign, policy and builtin operands (about 5300 cases), and the disabled operations;
  - wrapper and generic forms;
  - `numeric_limits` values and `std::hash`; duplicate symbols; header order;
  - the semantic probes of comparisons.adoc.
- Not reached:
  - a real `<windows.h>` and MSVC;
  - the C++23/26 batteries;
  - {fmt} (it is not installed here).

**L11 compile-time checks (L11-F4).**
- Ruled out:
  - GCC 16 and 14 at other optimization levels, with one form per file;
  - false positives through 22 path shapes;
  - extra warnings with the macro, and regions with optimization switched off;
  - the amalgamated header, the build switches, and exempt forms on Clang.
- Not reached:
  - a Clang sweep beyond `-O2`;
  - GCC 11, 12 and 14 beyond a 58-form subset, and GCC 15;
  - the library suite built with the macro;
  - the SIMD and bounded types.

**L12 proof to code (L12-F1, -F2).**
- Ruled out:
  - the WhyML integer predicates (17.5M cases);
  - the float classifiers and `compare` (about 4.2G cases);
  - the bit-level sNaN test on aarch64;
  - the transcription on other ISAs (QEMU);
  - the integer message sweep (41M cases), 23 float build modes, and the x87 `UNREACHABLE` path.
- Not reached:
  - Intel natively (container only), MSVC, native x87 and arm32;
  - DAZ beyond `f32`/`f64` `/` and `*`: SIMD lanes, `bounded_float`, `fpclassify` and `isnormal` also use `is_true_zero`.

**HX harness.** The exhaustive sweeps of `u8`, `i8`, `u16` and `i16` found nothing beyond HX-01 to HX-03.

### 4.3 Code with no proof behind it (L12)

From `hunts/L12-F1.md` and `hunts/L12-F2.md`. These are not findings; they are the code the Why3 models do not cover.

| Path | Where | Exercised by |
|---|---|---|
| Runtime overflow builtins (also on `__int128`) | `uib:524-530`, `:1055-1061`, `:1379-1397`; `sib:506-517`, `:1136-1147`, `:1608-1637` | L12-F1 H2, L04-F1 H1 |
| Windows intrinsic branches | `uib:532-578`, `:1063-1109`, `:1399-1444`; `sib:519-567`, `:1149-1196`, `:1639-1726` | nothing (K-23 by emulation) |
| Direction of a signed add/sub error, taken from the sign of `lhs` | `sib:500-504` | L12-F1 H2 |
| Error responses: clamp direction, wrapped fallback, `std::exit`, duplicated constexpr throws | `handle_error`/`handle_overflow` and `binary_*` | L12-F1 H2, L04-F1, L05-F1 |
| `0 / x` and `0 % x` fast paths; `MIN % -1` | `sib:2282-2286`, `:2577-2635` | L12-F1 H2 |
| Unsigned `++`/`--`, all shifts, bitwise operators | `uib:2096-2470` | L04-F1 H1, L09 |
| `widening_*`, generic `add<P>`, conversions between widths | both integer headers | L03, L04-F1 H7, L05 |
| The i64 product through `int128`; every 128-bit operation through Boost.Int128 | `sib:1733-1816`; `uib:1448-1466` | L12-F1 H2, L02 |
| `constexpr_issignaling` | `fb:425-458` | L12-F1 H3 |
| `is_true_zero` under flushing | `fb:471-482` | L12-F1 H1, H5 (K-14, K-24) |
| `nonfinite_result`, `overflowing_*`, `sat_f32`/`sat_f64` | `fb:2007-2070`, `:846-851` | L12-F1 H4 |
| Mapping a category to an exception or handler kind; the value after a handler | `fb:839-985` | L12-F1 H3, H4 |
| Operand extraction through the conversion operator before classification | `fb:843-844` | L12-F2 H1, H2 (K-25) |
| Exception type and message per failure; handler kind and message | `*_msg` helpers | L12-F2 H3, L04-F2 H6 |
| The compiler's constant folding of float operations | n/a | L04-F1 H3 |
| cmath, float conversions, `bounded_float`, SIMD lane kernels, bounded integers, utilities, bit, numeric, literals, text I/O | other headers | lanes L01, L03, L06 to L09 |
| CUDA and SYCL branches | all three basis headers | nothing (L13) |

`uib` is `inc/detail/unsigned_integer_basis.hpp`, `sib` is `inc/detail/signed_integer_basis.hpp`, and `fb` is `inc/detail/float_basis.hpp`.

### 4.4 Leads seen but not filed

- `std::numeric_limits<u32>::max()` is `u32{0}` when `limits.hpp` is not included (L10-F4). That is a silent wrong value in generic code and is worth a finding of its own.
- The failure-function names come from `__COUNTER__` (`compile_assert.hpp:137-141`), so the inline templates differ between translation units. This is an ODR question (L05-F2, L11-F4).
- compile_time_checks.adoc:78 says "the generated code is identical", which is false at `-O2`/`-O3`. Separately, Clang never diagnoses `next_multiple_of(x, 0)` (both L11-F4).
- Int128 extraction (L01-F1, L01-F2):
  - with `basefield` cleared, `"0x1A"` reads as 0;
  - tokens of 129 or more characters are split, and `noskipws` is ignored;
  - `eofbit` exception masks misfire.
- Int128 formatting:
  - `{:00000000005}` is accepted (L01-F3);
  - with exceptions off, invalid types are accepted and `{:c}` prints as decimal (L01-F3);
  - through {fmt}, 128-bit spec errors throw `std::logic_error` (L01-F2).
- Charconv hex `from_chars` mishandles `"0x10"`, `"."` and `"inf"` (L01-F2). Negative precisions other than -1 go to the fixed printer (L01-F3).
- Doc items:
  - the `numeric_limits` member functions are not `noexcept` (limits.adoc:88-96);
  - eight `Output:` blocks in examples.adoc are stale;
  - a space is missing in the bounded bitwise `static_assert` text (`bounded_integers.hpp:1484`).

### 4.5 Harness caveats

- GCC 14 to 16 at `-O2` miscompile several comparisons of the same float operands in one function: a NaN reads as equivalent, and bare `float` does it too (`review/scratch/L07-F1/gcc_bare_spaceship.cpp`). Float comparison sweeps in the GCC `-O2` configs are unreliable.
- Several reproductions exist only in containers, which are not harness configs: K-14, K-25, K-39, K-48, L02-F3-01, L08-F3-01 and L12-F2-02. `sn-matrix` passes on the host for all of them.
- The DAZ tests need FEAT_AFP (`FPCR.FIZ`) on aarch64, or MXCSR.DAZ on x86. The operation must stay between the control-word writes: the GCC build moved a multiply across them until the test used an out-of-line helper.
- `JAMFILE_SNIPPET.txt` follows the format of `test/Jamfile` but was not run through b2. The tests were built with `review/harness/bin/sn-cxx`, plus the Jamfile warning flags as errors. The snippet comments out three lines: K-51 (it allocates 2 GiB, so it is opt-in), and K-53 and K-54 (diagnostic-text checks that pass under b2 whatever the fix).

---

## 5. Process stats

- **Hunters:** all 25 hunters in PLAN 9 ran, in a pilot of 3 and four waves (6, 6, 6, 4), plus the harness phase (HX). None hit the turn cap. Two hunters withdrew ids as duplicates (L01-F1-05, L04-F1-01); those are not counted.
- **Findings:** 83 (80 from hunters, 3 from the harness). Every finding has a verdict and a `min.cpp`, so none is unvalidated.
- **Verdicts:** 64 CONFIRMED, 17 SPEC-AMBIGUITY, 2 UNINTERESTING, 0 NOT-REPRODUCED, 0 INTENDED.
- **Confirmed rate:** 64 / 83 = 77%. **NOT-REPRODUCED rate:** 0%.
- **False-positive rate** here means (NOT-REPRODUCED + INTENDED + UNINTERESTING) / filed. SPEC-AMBIGUITY is counted separately: those claims reproduced, but the contract does not decide them.

| Lane | Hunters | Filed | Confirmed | Spec-ambiguity | False positive | FP rate |
|---|---|---|---|---|---|---|
| HX | harness | 3 | 3 | 0 | 0 | 0% |
| L01 | 3 | 15 | 14 | 1 | 0 | 0% |
| L02 | 3 | 9 | 7 | 2 | 0 | 0% |
| L03 | 2 | 10 | 8 | 2 | 0 | 0% |
| L04 | 3 | 8 | 6 | 1 | 1 (L04-F2-02) | 13% |
| L05 | 2 | 6 | 6 | 0 | 0 | 0% |
| L06 | 3 | 8 | 8 | 0 | 0 | 0% |
| L07 | 2 | 4 | 1 | 3 | 0 | 0% |
| L08 | 2 | 5 | 2 | 2 | 1 (L08-F1-02) | 20% |
| L09 | 1 | 3 | 1 | 2 | 0 | 0% |
| L10 | 1 | 4 | 1 | 3 | 0 | 0% |
| L11 | 1 | 4 | 4 | 0 | 0 | 0% |
| L12 | 2 | 4 | 3 | 1 | 0 | 0% |
| Total | 25 | 83 | 64 | 17 | 2 | 2.4% |

- **Severity, hunter against validator (confirmed findings):** 6 changes.
  - Lowered: L01-F3-01 (S2 to S3), L01-F3-02 (S1 to S2), L03-F4-05 (S2 to S3), L04-F2-04 (S1 to S3).
  - Raised: L08-F1-03 (S2 to S1), L12-F1-02 (S2 to S1).
  - Among the SPEC-AMBIGUITY findings, six proposed S2s became S3 or S4, and two S3s became S4.
- **Clustering:** the 64 confirmed findings form 54 clusters. Six clusters have more than one member: K-02 (five), K-03, K-18, K-19, K-40 and K-49. Two findings also have a second root cause, cross-referenced to K-20: L06-F3-05 and L06-F3-03.
- **Regression tests:** 54 written, one per cluster: 32 run, 11 compile and 11 compile-fail tests. Each was built in gcc-O2 and clang-O2, with and without the `test/Jamfile` warning flags as errors.
  - 47 fail today on the host, in both compilers or in the one compiler the finding names.
  - 4 fail only in a container, verified here: K-14 (icpx), K-25 (i686 at `-O0`), K-39 (x86-64 GCC 16 with `-std=c++26`) and K-48 (GCC 13.3).
  - 1 cannot be shown here: K-23 (cl.exe).
  - 2 assert diagnostic text (K-53, K-54). Under b2 they are passing compile-fail tests, but today's output shows the defect: the message reads "Unsigned division by zero", and Clang names only `unsigned_integer_basis.hpp:1749`.
  - The full per-config table is at the end of `review/triage/CLUSTERS.md`.
- **Cost (from STATUS.md):** each hunter took 29 to 109 minutes and 304k to 586k tokens. Each validator took 3 to 21 minutes and 61k to 176k tokens, about 8.3M tokens over the 83 verdicts.

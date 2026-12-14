# Clusters of confirmed findings

Written by `sn-triage` on 2026-12-14 from `review/findings/*/claim.md`, `review/verdicts/<id>.md`,
`review/verdicts/<id>/min.cpp` and the library sources at the review baseline.

**Inputs.** 83 findings, 83 verdicts (none unvalidated). 64 CONFIRMED findings are clustered here.
17 SPEC-AMBIGUITY findings go to the spec questions in `review/REPORT.md`. 2 UNINTERESTING findings
are counted in the process stats only.

**Method.**

- A cluster is one defect: the findings in it trace to the same function or branch, and one change
  there would fix all of them. Where two findings show the same pattern in different functions
  (HX-01 vs L06-F3-04, shl vs shr with `widen`, byteswap vs bitswap, the two `is_true_zero`
  branches, the three `operator>>` defects, the compile-assert mechanisms), they are separate
  clusters with a cross reference.
- Severity is the highest validator severity among the members. No severity was raised. None was
  lowered either; where a verdict names a ruling that would lower it, the cluster says so under
  "Depends on".
- A finding with two root causes has one primary cluster and a cross reference from the other.
  It is counted once.
- Paths: `inc/` is `include/boost/safe_numbers/`. Upstream paths are relative to the Boost root.
  Line numbers are at the review baseline (`review/.tripwire-baseline`).
- "Configs" are the harness configs from `review/harness/ENV.md`. "All host configs" means gcc-O0,
  gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan and clang-fuzz.
- Every cluster names one regression test in `review/regressions/`. Build results are in the table at
  the end of this file.

## Summary

| Cluster | Sev | Title | Members |
|---|---|---|---|
| K-01 | S1 | Bounded to bounded conversion narrows through the target basis before validating | HX-01 |
| K-02 | S1 | Conversion operators accept every type `std::is_signed`/`std::is_unsigned` admits; the float target's range test is UB | L03-F1-03, L06-F3-02, L03-F4-02, L10-F4-01, L03-F4-05 |
| K-03 | S1 | `operator>>` assigns the target whether or not the extraction succeeded | L06-F3-01, L01-F2-02 |
| K-04 | S1 | `operator>>` narrows the 8-bit intermediate with no range check | L01-F1-01 |
| K-05 | S1 | `operator>>` negative-sign guard peeks before whitespace is skipped | L01-F1-02 |
| K-06 | S1 | `_u128`/`_i128` parse only decimal digits and ignore a partial parse | L03-F1-01 |
| K-07 | S1 | `shl<overflow_policy::widen>` sends its error set to `BOOST_SAFE_NUMBERS_UNREACHABLE` | L04-F2-03 |
| K-08 | S1 | `gcd` and `lcm` call `std::gcd`/`std::lcm` outside their preconditions | L04-F3-01 |
| K-09 | S1 | `rotl`/`rotr` negate the `int` count before the unsigned cast | L04-F3-02 |
| K-10 | S1 | `bit_ceil`/`bit_floor` on `bounded_uint` inherit the wrap to 0 and throw inside `noexcept` | L06-F3-03 |
| K-11 | S1 | `bounded_float` cross-basis conversion turns a finite value into an infinity with no error | L06-F3-04 |
| K-12 | S1 | `lround`, `llround`, `lrint`, `llrint` never check that the result fits `i64` | L07-F1-01 |
| K-13 | S1 | `partial_load`/`partial_store` clamp the count in the caller's size type | L08-F1-03 |
| K-14 | S1 | Bit-level `is_true_zero` disagrees with DAZ hardware; division classification reaches `UNREACHABLE` | L12-F1-02 |
| K-15 | S1 | Charconv float `to_chars` size precheck is too small (writes past `last`) | L01-F2-03 |
| K-16 | S1 | Charconv `from_chars` hex passes the base 16 significand to the decimal path | L01-F2-05 |
| K-17 | S1 | Int128 wide-character `operator>>` narrows each character to `char` | L01-F1-03 |
| K-18 | S1 | Boost.Random `uniform_int_distribution` drops the lower bound for power-of-engine ranges | L02-F1-02, L06-F1-02 |
| K-19 | S2 | `from_chars` wrappers assign `value = T{result}` unconditionally | HX-02, L01-F1-06, L01-F2-01 |
| K-20 | S2 | `abs_diff`, `div_ceil`, `next_multiple_of` are `noexcept` but call throwing operators | L05-F2-05 |
| K-21 | S2 | `div_ceil`/`next_multiple_of` hold the quotient, remainder and increment as bounded `T` | L06-F3-05 |
| K-22 | S2 | Cooked literal operators take `unsigned long long`, so GCC passes tokens of 2^64 or more modulo 2^64 | L03-F1-02 |
| K-23 | S2 | Windows intrinsic `i64` multiplication passes 0 to `on_error` instead of the wrapped product | L05-F1-01 |
| K-24 | S2 | `is_true_zero` compares with 0.0, so a DAZ subnormal divisor is classified as a zero divisor | L12-F1-01 |
| K-25 | S2 | Float operators read operands through a by-value conversion that quiets sNaN on i686 at `-O0` | L12-F2-01 |
| K-26 | S2 | Clang compile-assert link mode leaves an undefined symbol that a shared library accepts | L05-F2-03 |
| K-27 | S2 | Charconv float `to_chars` size precheck is too large (spurious `value_too_large`) | L01-F2-04 |
| K-28 | S2 | Charconv hex `to_chars` keeps the sign bit in the exponent field | L01-F3-02 |
| K-29 | S2 | Int128 `operator>>` reads a whole token and puts back the rest | L02-F2-03 |
| K-30 | S3 | Constant-evaluated branches use a raw `throw`, so `-fno-exceptions` builds fail | HX-03 |
| K-31 | S3 | Safe integer types are not structural, so they cannot be bounds | L06-F1-01 |
| K-32 | S3 | `bounded_uint`/`bounded_int` constructor from `underlying_type` accepts `bool` | L03-F1-05 |
| K-33 | S3 | No conversion between two safe integer types | L03-F4-01 |
| K-34 | S3 | `numeric_limits` drops `has_denorm`/`has_denorm_loss` from C++23 on | L03-F4-04 |
| K-35 | S3 | `byteswap` on `i128` calls `boost::core::byteswap`, which rejects `int128` | L02-F1-01 |
| K-36 | S3 | `bitswap` on signed types calls the unsigned-only `bitswap_impl` | L02-F1-03 |
| K-37 | S3 | `div_ceil` applies `^` to signed safe types | L09-F1-01 |
| K-38 | S3 | `shr<overflow_policy::widen>` is accepted and routed to `UNREACHABLE` | L04-F2-04 |
| K-39 | S3 | `simd.hpp` uses `raw_lanes`, declared only by the array backend | L08-F1-01 |
| K-40 | S3 | Compile-assert guard on a 128-bit class object is never constant | L02-F2-01, L05-F2-02 |
| K-41 | S3 | Compile-assert MIN / -1 guard contains a `numeric_limits` call that Clang does not fold | L11-F4-01 |
| K-42 | S3 | Compile-assert signed division and modulo by zero have no handler exemption | L04-F1-03 |
| K-43 | S3 | Compile-assert guard on the condition fires when a bounded domain proves the violation | L06-F2-01 |
| K-44 | S3 | Compile-assert fires on runtime operands fixed by a dominating comparison | L05-F2-01 |
| K-45 | S3 | Compile-assert fires behind a guard the optimizer does not fold (128-bit quotient test) | L02-F2-04 |
| K-46 | S3 | Compile-assert fires on the unselected arm that GCC 15/16 ASan keeps alive | L05-F2-04 |
| K-47 | S3 | Compile-assert checks on helper parameters depend on GCC's early-inlining budget | L11-F4-02 |
| K-48 | S3 | Compile-assert condition guards on overflow-builtin results are not folded by GCC 11 to 13 | L11-F4-03 |
| K-49 | S3 | Int128 `std::format` parser rejects `L`, dynamic width and `c` | L01-F3-04, L02-F2-02 |
| K-50 | S3 | Int128 format width parser overflows `int` | L01-F3-01 |
| K-51 | S3 | Charconv float `to_chars` precision arithmetic overflows `int` | L01-F3-03 |
| K-52 | S3 | Charconv constexpr integer `to_chars` forms a pointer before its buffer | L01-F1-04 |
| K-53 | S4 | Constant-evaluated unsigned division by zero has a different message than runtime | L04-F2-01 |
| K-54 | S4 | Clang reports a caught compile-assert violation only at a library line | L11-F4-04 |

Totals: 54 clusters. S1: 18, S2: 11, S3: 23, S4: 2. Upstream: Charconv 6 (K-15, K-16, K-27, K-28,
K-51, K-52), Int128 4 (K-17, K-29, K-49, K-50), Random 1 (K-18), Core and Int128 1 (K-09).

---

## S1

### K-01: Bounded to bounded conversion narrows through the target basis before validating

- **Members:** HX-01 (S1 soundness).
- **Severity:** S1.
- **Root cause:** `inc/bounded_integers.hpp:197` (`bounded_uint`), `inc/bounded_integers.hpp:789` (`bounded_int`).
- **Explanation:** The conversion operator to `bounded_uint<Min2, Max2>` casts the raw source value to
  the target's basis type (`static_cast<target_basis>(raw)`) and only then lets the target constructor
  check `[Min2, Max2]`. When the target basis is narrower, the cast already reduced the value modulo
  2^N, so the constructor validates the wrong number. `bounded_uint<0, 100000>{65580}` converts to
  `bounded_uint<0, 255>` as 44; `bounded_int<-1000, 1000>{200}` converts to `bounded_int<-100, 100>`
  as -56. A target that spans its whole basis can never reject. The sibling conversion to a plain
  `u8` checks and throws. Constant evaluation accepts it too.
- **Affected:** every `bounded_uint`/`bounded_int` pair whose target basis is narrower than the source
  basis; all host configs, runtime and constant evaluation.
- **Fix belongs:** in the two conversion operators: compare the raw source value with `Min2`/`Max2`
  (or with the target basis range) before any narrowing cast.
- **Depends on:** nothing open; no doc line describes a modulo reduction.
- **See also:** K-11 (the same pattern in `bounded_float`).
- **Repro:** `review/verdicts/HX-01/min.cpp`. **Test:** `review/regressions/test_review_K-01_bounded_narrower_basis.cpp`.

### K-02: Conversion operators accept every type `std::is_signed`/`std::is_unsigned` admits; the float target's range test is UB

- **Members:** L03-F1-03 (S1 ub), L06-F3-02 (S1 ub), L03-F4-02 (S3 api), L10-F4-01 (S3 api), L03-F4-05 (S3 api).
- **Severity:** S1.
- **Root cause:** `inc/detail/type_traits.hpp:26` and `:29` (the two traits), reached through
  `inc/detail/unsigned_integer_basis.hpp:72-73`, `inc/detail/signed_integer_basis.hpp:72-73`,
  `inc/bounded_integers.hpp:159-161`, `:749-751` and `valid_signed_bound` at `inc/detail/type_traits.hpp:302`.
  The UB itself is at `inc/detail/signed_integer_basis.hpp:423` and `inc/bounded_integers.hpp:759`.
- **Explanation:** `is_fundamental_unsigned_integral` is `std::is_unsigned_v<T>` and
  `is_fundamental_signed_integral` is `std::is_signed_v<T>` (plus the int128 types). The first is true
  for `bool`, `char8_t`, `char16_t`, `char32_t` and Clang's `unsigned _BitInt(N)`; the second for
  `float`, `double`, `long double` and, where signed, `char` and `wchar_t`. The conversion operators,
  the bounded conversion operators and `valid_signed_bound` all use them. Results: `if (u8{2})` and
  `static_cast<char8_t>(u16{...})` compile (L03-F4-02); `bounded_int<0.5, 1.5>` compiles and admits 0
  (L10-F4-01); `static_cast<unsigned _BitInt(7)>(u8{200})` compiles and, because the range test
  compares `sizeof`, returns 72 (L03-F4-05). For `float` the narrowing branch evaluates
  `static_cast<std::int64_t>(std::numeric_limits<float>::max())`, which is UB for every input:
  `static_cast<float>(i64{5})` throws at clang-O2, traps at clang-O1 and on x86-64 throws with GCC at
  `-O0` (L03-F1-03); `bounded_int` to `float` does the same (L06-F3-02).
- **Affected:** all safe integer types, `sat_`/`strict_`/handler forms, `bounded_uint`, `bounded_int`;
  UB rows on `i64`/`sat_i64`/`strict_i64` and 64-bit `bounded_int` bases to `float`; all host configs
  (UB reported by clang-ubsan and constant evaluation; `_BitInt` row Clang only).
- **Fix belongs:** restrict the conversion-target and bound traits to the standard non-`bool`,
  non-character integer types plus the int128 types (an allowlist, so `_BitInt` is excluded as well).
  C.CONV.TARGETS.1 (Q-05) says these targets must not compile, which removes the UB with them.
- **Depends on:** Q-05 answer (a) as written. A narrower reading would move only the character-type
  rows of L03-F4-02 to a spec question; the UB and `bool` rows stand.
- **Notes:** L03-F4-05 is fixed by this change only if the trait becomes an allowlist; its `sizeof`
  range test (`inc/detail/unsigned_integer_basis.hpp:507`) would also be wrong for any same-size
  narrower target. Discrepancy D-04 is this cluster.
- **Repro:** `review/verdicts/L03-F1-03/min.cpp` (also L06-F3-02, L03-F4-02, L10-F4-01, L03-F4-05).
  **Test:** `review/regressions/compile_fail_review_K-02_signed_to_float.cpp`.

### K-03: `operator>>` assigns the target whether or not the extraction succeeded

- **Members:** L06-F3-01 (S1 ub), L01-F2-02 (S2 completeness).
- **Severity:** S1.
- **Root cause:** `inc/iostream.hpp:42-44`, `:48-50`, `:54-56`.
- **Explanation:** Each branch declares an uninitialized temporary, runs `is >> temp` and then
  assigns `v = static_cast<LibType>(...)` without looking at the stream state. When the sentry fails
  (exhausted or already failed stream) the temporary is never written and its indeterminate value is
  copied into the target (L06-F3-01). When the text is invalid, the standard extractor stores 0 and
  sets failbit, and the assignment then constructs the target from 0; for a bounded type whose range
  excludes 0 that throws `std::domain_error` instead of only setting failbit (L01-F2-02).
- **Affected:** every safe integer and bounded integer type through `operator>>`; all host configs.
  The UB row needs no bounded type.
- **Fix belongs:** in `operator>>`: assign `v` only when the extraction succeeded (`!is.fail()`), and
  leave it unmodified otherwise.
- **Depends on:** the reading that an exhausted stream is "input that is not a number" (L06-F3-01),
  and Q-07 answer (a) for the bounded rows (L01-F2-02).
- **Repro:** `review/verdicts/L06-F3-01/min.cpp`, `review/verdicts/L01-F2-02/min.cpp`.
  **Test:** `review/regressions/test_review_K-03_extraction_failure_assigns.cpp`.

### K-04: `operator>>` narrows the 8-bit intermediate with no range check

- **Members:** L01-F1-01 (S1 soundness).
- **Severity:** S1.
- **Root cause:** `inc/iostream.hpp:44` and `:50`.
- **Explanation:** For an 8-bit underlying type the extractor reads into a 32-bit temporary and stores
  `static_cast<std::uint8_t>(temp)` (or `std::int8_t`). Any value outside the 8-bit range is reduced
  modulo 256 and stored with the stream still good: `"300"` into `u8` gives 44, `"200"` into `i8`
  gives -56.
- **Affected:** `u8`, `i8`, their policy forms, and bounded types with an 8-bit basis; all host configs.
- **Fix belongs:** in the two 8-bit branches: range check the 32-bit temporary against the target
  before the cast, and report an out-of-range value the way C.IO.IN.1 (Q-07) says.
- **Depends on:** Q-07 answer (a). A ruling that iostream.adoc:78 overrides Q-07 for `u8` would
  leave only the `i8` and bounded rows.
- **See also:** K-03, K-05 (same function, different branches).
- **Repro:** `review/verdicts/L01-F1-01/min.cpp`. **Test:** `review/regressions/test_review_K-04_extraction_8bit_range.cpp`.

### K-05: `operator>>` negative-sign guard peeks before whitespace is skipped

- **Members:** L01-F1-02 (S1 soundness).
- **Severity:** S1.
- **Root cause:** `inc/iostream.hpp:34`.
- **Explanation:** The unsigned guard tests `is.peek() == '-'` before the standard extractor skips
  leading whitespace. With `" -5"` the peek sees the space, the guard passes, and the standard
  unsigned extractor then accepts `-5` and stores its value modulo 2^N with the stream good, so
  `u32` receives 4294967291.
- **Affected:** every unsigned safe type and `bounded_uint` with whitespace before a minus sign
  (the default `skipws`); all host configs.
- **Fix belongs:** at `inc/iostream.hpp:34`: skip whitespace (honoring `skipws`) before the peek,
  or test the sign after extraction.
- **Depends on:** Q-07 answer (a).
- **Repro:** `review/verdicts/L01-F1-02/min.cpp`. **Test:** `review/regressions/test_review_K-05_extraction_negative_after_whitespace.cpp`.

### K-06: `_u128`/`_i128` parse only decimal digits and ignore a partial parse

- **Members:** L03-F1-01 (S1 soundness).
- **Severity:** S1.
- **Root cause:** `inc/literals.hpp:68-84` (`_u128`) and the `_i128` operator below it.
- **Explanation:** The raw literal operators pass the token text to `int128::detail::from_chars` in
  base 10 and check only for `EDOM` and `EINVAL`. A token with a `0x`/`0b` prefix, a digit
  separator or a floating form stops the parse early, the partial result is returned and no error is
  raised: `0x10_u128` is 0 and `1'000_u128` is 1.
- **Affected:** `_u128`, `_i128`; all host configs, runtime and constant evaluation.
- **Fix belongs:** in the two raw literal operators: handle the base prefixes and separators, and treat
  a parse that does not consume the whole token as `std::invalid_argument`.
- **Depends on:** nothing open; literals.adoc:19 promises `std::invalid_argument` on invalid input.
- **Repro:** `review/verdicts/L03-F1-01/min.cpp`. **Test:** `review/regressions/test_review_K-06_u128_literal_tokens.cpp`.

### K-07: `shl<overflow_policy::widen>` sends its error set to `BOOST_SAFE_NUMBERS_UNREACHABLE`

- **Members:** L04-F2-03 (S1 ub).
- **Severity:** S1.
- **Root cause:** `inc/detail/unsigned_integer_basis.hpp:3035-3041` (the `shl` entry point accepts any
  `overflow_policy`) and the final `else` of the generic shift helper at `:2282`.
- **Explanation:** `shl<P>` forwards to `shl_impl<P>`, whose generic helper handles `throw_exception`,
  `saturate`, `strict` and handlers and ends in `BOOST_SAFE_NUMBERS_UNREACHABLE`. `widen` reaches that
  `else` for every operand pair in the C.UINT.SHL.1 error set, for example `shl<widen>(u8{1}, u8{7})`.
  UBSan traps it, constant evaluation rejects it, and optimized builds return garbage or fold later
  tests (`count >= 8` evaluates false after `shl<widen>(u8{1}, u8{200})`).
- **Affected:** `shl<overflow_policy::widen>` on `u8` to `u64` (and the policy forms); all host
  configs except the sanitizer ones, which abort.
- **Fix belongs:** implement `widen` for `shl` as Q-14 requires, in `shl_impl`'s dispatch; until then a
  `static_assert` at the entry point is the minimum (it removes the UB but not the Q-14 gap).
- **Depends on:** Q-14 answer (b): `shl<widen>` is in contract and must have no UB.
- **See also:** K-38 (`shr<widen>`, which must instead be rejected).
- **Repro:** `review/verdicts/L04-F2-03/min.cpp`. **Test:** `review/regressions/test_review_K-07_shl_widen.cpp`.

### K-08: `gcd` and `lcm` call `std::gcd`/`std::lcm` outside their preconditions

- **Members:** L04-F3-01 (S1 ub).
- **Severity:** S1.
- **Root cause:** `inc/numeric.hpp:35` (`gcd`) and `:53` (`lcm`).
- **Explanation:** Both functions pass the raw values to `std::gcd`/`std::lcm`. Those require that
  `|m|` and `|n|` are representable and, for `lcm`, that the result is representable; both standard
  libraries negate the operand in the signed common type. An operand equal to MIN is therefore UB even
  when the result fits (`gcd(i32{MIN}, i32{6})` is 2 but is not a constant expression and UBSan reports
  it), and an `lcm` that does not fit aborts at gcc `-O0` or returns another value with no error. The
  functions are also `noexcept`, so no error can be reported through them as written.
- **Affected:** `gcd`/`lcm` on `i8` to `i64` and their policy forms (MIN operand); `lcm` overflow on
  the unsigned and signed types up to 64 bits; the 128-bit types go through Int128 and the verdict
  lists a `u128` row; runtime and constant evaluation.
- **Fix belongs:** in `inc/numeric.hpp`: compute on magnitudes in the unsigned type and check the
  `lcm` product, reporting through the type's policy.
- **Depends on:** if signed `gcd`/`lcm` are ruled unsupported (numeric.adoc:14 lists only unsigned),
  rows 1 to 5, 8 and 9 drop; rows 6, 7 and the `u128` row stay at S1. Discrepancy D-23 is part of this.
- **Repro:** `review/verdicts/L04-F3-01/min.cpp`. **Test:** `review/regressions/test_review_K-08_gcd_lcm_preconditions.cpp`.

### K-09: `rotl`/`rotr` negate the `int` count before the unsigned cast

- **Members:** L04-F3-02 (S1 ub; upstream core, int128).
- **Severity:** S1.
- **Root cause:** `boost/core/bit.hpp:658` and `:667`; `libs/int128/include/boost/int128/bit.hpp:103`
  and `:110` (for `u128`). Reached from `inc/bit.hpp:143-144` and `:167-168`.
- **Explanation:** Both libraries compute `static_cast<unsigned>(-s)`. The negation happens in `int`,
  which overflows for `s == INT_MIN`. `std::rotl` is defined for that count. Every unsigned safe
  type hits it: the call is not a constant expression and UBSan reports it.
- **Affected:** `rotl`/`rotr` on `u8` to `u128` with count `INT_MIN`; all host configs (UBSan,
  constant evaluation).
- **Fix belongs:** in Boost.Int128 `bit.hpp:103`/`:110` and Boost.Core `bit.hpp:658`/`:667` (negate in
  `unsigned`); Boost.Core is not one of the three libraries in scope, so safe_numbers can also reduce
  the count in `inc/bit.hpp` before the call.
- **Depends on:** a ruling that the count has an implied `s > INT_MIN` precondition would make it doc S4.
- **Repro:** `review/verdicts/L04-F3-02/min.cpp`. **Test:** `review/regressions/compile_review_K-09_rotl_int_min.cpp`.

### K-10: `bit_ceil`/`bit_floor` on `bounded_uint` inherit the wrap to 0 and throw inside `noexcept`

- **Members:** L06-F3-03 (S1 soundness).
- **Severity:** S1.
- **Root cause:** `inc/bit.hpp:57-86` (`bit_ceil`) and `:89-97` (`bit_floor`).
- **Explanation:** Both are `noexcept` and build the result with `UnsignedInt{...}`, the checking
  bounded constructor. `boost::core::bit_ceil` narrows its result with `static_cast<T>`, so a power of
  two that does not fit the underlying type comes back as 0; when 0 is inside `[Min, Max]` it is
  returned silently (`bit_ceil(bounded_uint<0, 200>{150})` is 0, also in constant evaluation). When the
  result is outside `[Min, Max]`, the constructor throws inside `noexcept` and the process terminates.
- **Affected:** `bounded_uint` with any basis; all host configs, runtime and constant evaluation.
- **Fix belongs:** in `inc/bit.hpp`: for bounded types check that the power of two fits the underlying
  type and the domain before constructing, and drop `noexcept` where the bounded constructor can throw.
- **Depends on:** if bit.adoc:44 stays a precondition for `bounded_uint` too, the returned-0 rows become
  INTENDED and the cluster is S2 (the terminate rows).
- **Notes:** the terminate rows are discrepancy D-24 and the same `noexcept` pattern as K-20.
- **Repro:** `review/verdicts/L06-F3-03/min.cpp`. **Test:** `review/regressions/test_review_K-10_bounded_bit_ceil.cpp`.

### K-11: `bounded_float` cross-basis conversion turns a finite value into an infinity with no error

- **Members:** L06-F3-04 (S1 soundness; rows 4 and 5 only).
- **Severity:** S1.
- **Root cause:** `inc/bounded_floats.hpp:136-142`.
- **Explanation:** The conversion to another `bounded_float` casts the raw `double` to the target's
  `float` basis and then lets the target constructor check the bounds. A finite value above
  `FLT_MAX` becomes infinity in the cast, and when the target bound is infinite the constructor's
  `raw > max_raw` test is false, so `bounded_float<0.0, 1e300>{1e200}` converts to
  `bounded_float<0.0f, inf>` as `+inf` with no error. bounded_float.adoc:118 documents
  `std::overflow_error` for a narrowing that overflows to infinity, and `operator float` does check
  (`:114`). The validator did not uphold the claim's rows 1 to 3 (a value within half an ulp outside a
  bound rounding onto it); they are not part of this cluster.
- **Affected:** `bounded_float` with a `double` basis converted to one with a `float` basis and an
  infinite bound; all host configs.
- **Fix belongs:** in the conversion operator: test the narrowed value for a finite-to-infinite change
  (as `operator OtherBasis` does) before constructing the target.
- **Depends on:** a ruling that bounded_float.adoc:118 covers only the builtin `float` target, or that
  an infinite bound opts in to infinities from any source, makes it a doc gap (at most S4).
- **See also:** K-01.
- **Repro:** `review/verdicts/L06-F3-04/min.cpp`. **Test:** `review/regressions/test_review_K-11_bounded_float_narrowing.cpp`.

### K-12: `lround`, `llround`, `lrint`, `llrint` never check that the result fits `i64`

- **Members:** L07-F1-01 (S1 soundness).
- **Severity:** S1.
- **Root cause:** `inc/cmath.hpp:250-296`.
- **Explanation:** The wrappers reject NaN and infinity and then return
  `i64{static_cast<std::int64_t>(std::lround(v))}`. For a finite argument whose rounded value is
  outside `long`/`long long`, the standard result is unspecified (it raises `FE_INVALID`), and the
  wrapper returns it as a value: `lround(f64{0x1p63})` is `INT64_MAX` on aarch64 and `INT64_MIN` on
  x86-64, with no error.
- **Affected:** the four functions on `f32`, `f64`; all host configs; x86-64 confirmed by the validator.
- **Fix belongs:** in the four wrappers: compare the argument with the representable range (in the
  float domain, exactly) before calling the standard function.
- **Depends on:** Q-12 answer (a). Option (b) would make it doc S4.
- **Repro:** `review/verdicts/L07-F1-01/min.cpp`. **Test:** `review/regressions/test_review_K-12_lround_out_of_range.cpp`.

### K-13: `partial_load`/`partial_store` clamp the count in the caller's size type

- **Members:** L08-F1-03 (S1 ub).
- **Severity:** S1.
- **Root cause:** `inc/detail/simd/vec.hpp:750-762` (`clamp_count`).
- **Explanation:** `clamp_count(n, lanes)` compares `n < static_cast<R>(lanes)`. When `R` is an 8-bit
  size type and `lanes` is 256 (or 128 for a signed 8-bit difference type), the cast wraps to 0, the
  comparison is false, and the full lane count is used. `partial_load` then reads past the range and
  does not zero-fill, and `partial_store` overwrites elements past the range (ASan reports it).
- **Affected:** `partial_load`/`partial_store` with a user range whose `size()` is an 8-bit type and
  `N >= 256`, or an iterator with an 8-bit difference type and `N >= 128`; both backends (shared front end).
- **Fix belongs:** in `clamp_count`: compare in a type wide enough for both (for example `std::size_t`
  or `long long` after the sign test) instead of casting `lanes` to `R`.
- **Depends on:** if simd.adoc:209's list of range kinds is exhaustive, the range half becomes api S3;
  the iterator half stands.
- **Repro:** `review/verdicts/L08-F1-03/min.cpp`. **Test:** `review/regressions/test_review_K-13_partial_load_narrow_size.cpp`.

### K-14: Bit-level `is_true_zero` disagrees with DAZ hardware; division classification reaches `UNREACHABLE`

- **Members:** L12-F1-02 (S1 ub; needs Intel compiler).
- **Severity:** S1.
- **Root cause:** `inc/detail/float_basis.hpp:474-478` (Intel branch of `is_true_zero`) and the
  `BOOST_SAFE_NUMBERS_UNREACHABLE` at `:1645` in the division classifier.
- **Explanation:** Under `__INTEL_COMPILER`/`__INTEL_LLVM_COMPILER` `is_true_zero` tests the bit
  pattern, so a subnormal divisor is not zero. With DAZ set, the hardware reads it as zero, so
  `0 / subnormal` and `subnormal / subnormal` produce NaN from operands the classifier does not see as
  NaN or zero. No branch matches and the classifier reaches `UNREACHABLE`: f32/f64 return NaN with no
  error, report underflow with -inf handed to the handler, or trap. The same holds in
  `checked_float_multiplication` (`:1326`).
- **Affected:** f32, f64, all policies, on icpx (confirmed with icpx 2026.1 at `-O0` precise and strict
  and `-O2` strict). A default icpx `-O2` build starts with DAZ and FTZ on.
- **Fix belongs:** in the division (and multiplication) classifier: classify from the computed result
  as well (a NaN result from non-NaN operands is an invalid operation), so no input reaches
  `UNREACHABLE` whatever `is_true_zero` says.
- **Depends on:** a native x86-64 icpx run that disagrees, or a ruling that DAZ on icpx is out of contract.
- **See also:** K-24 (the other branch of the same function, opposite error).
- **Repro:** `review/verdicts/L12-F1-02/min.cpp`, `review/verdicts/L12-F1-02/run-icpx.sh`.
  **Test:** `review/regressions/test_review_K-14_daz_zero_over_subnormal.cpp`.

### K-15: Charconv float `to_chars` size precheck is too small (writes past `last`)

- **Members:** L01-F2-03 (S1 ub; upstream charconv).
- **Severity:** S1.
- **Root cause:** `libs/charconv/src/to_chars_float_impl.hpp:676` and `:766` (hex zero: only
  `first >= last` is tested, then `memcpy(first, "0p+0", 4)`); `libs/charconv/src/to_chars.cpp:334`
  (scientific: the threshold uses `num_digits(0) == 0` for the exponent and undercounts).
- **Explanation:** For hex zero and for shortest scientific/general output, the buffer-size test
  accepts a buffer up to 4 bytes too small; the function writes past `last` and returns success with
  `ptr > last`. 12870 of 100000 `i * 0.1` values overrun a buffer one byte short in `scientific`.
  The safe_numbers wrapper (`inc/charconv.hpp:54-68`) only forwards.
- **Affected:** `to_chars` of `f32`, `f64`, `bounded_float` (and bare `float`/`double` through Charconv);
  all host configs; ASan reports the write.
- **Fix belongs:** in Boost.Charconv: test the remaining length before the hex zero `memcpy` and make
  the scientific threshold count the exponent digits that are written.
- **Depends on:** nothing open (a too-small buffer is a documented case).
- **See also:** K-27 (same prechecks, opposite error), K-51.
- **Repro:** `review/verdicts/L01-F2-03/min.cpp`. **Test:** `review/regressions/test_review_K-15_float_to_chars_overrun.cpp`.

### K-16: Charconv `from_chars` hex passes the base 16 significand to the decimal path

- **Members:** L01-F2-05 (S1 soundness; upstream charconv).
- **Severity:** S1.
- **Root cause:** `libs/charconv/src/from_chars_float_impl.hpp:83-92` (with `include/boost/charconv/detail/parser.hpp:197-198`).
- **Explanation:** With `chars_format::hex` the parsed significand and exponent are handed to the
  decimal conversion, which scales by powers of 10. Text written by `to_chars(hex)` reads back as
  another value with no error (`1.8p+0` reads as 2.4), or as `result_out_of_range` near `p-1022`.
- **Affected:** `from_chars(..., chars_format::hex)` on `f32`, `f64`, `bounded_float`; all host configs.
- **Fix belongs:** in Boost.Charconv `from_chars_float_impl.hpp`: route hex input to a binary
  (power of 2) conversion. Charconv's own test excludes hex from the round trip.
- **Depends on:** a ruling that charconv.adoc:189 (delegation) is the whole contract would leave a doc
  S4 item for safe_numbers and an upstream report.
- **Repro:** `review/verdicts/L01-F2-05/min.cpp`. **Test:** `review/regressions/test_review_K-16_hex_from_chars.cpp`.

### K-17: Int128 wide-character `operator>>` narrows each character to `char`

- **Members:** L01-F1-03 (S1 soundness; upstream int128).
- **Severity:** S1.
- **Root cause:** `libs/int128/include/boost/int128/iostream.hpp:64-67`.
- **Explanation:** The extractor reads a `charT` token and copies it to a `char` buffer with
  `static_cast<char>`. A wide character outside ASCII whose low byte is a digit (for example
  `L'\x0131'`, low byte `0x31`) becomes that digit, so the number is parsed and stored with the stream
  good. safe_numbers forwards `u128`/`i128` to it (`inc/iostream.hpp:54-56`).
- **Affected:** `u128`, `i128` and their policy forms with `wchar_t`, `char16_t`, `char32_t` streams;
  all host configs.
- **Fix belongs:** in Int128 `iostream.hpp`: reject any character that does not narrow losslessly
  (`is.narrow(c, 0)` or a range test) before the copy.
- **Depends on:** a ruling that `operator>>` supports `char` streams only.
- **Repro:** `review/verdicts/L01-F1-03/min.cpp`. **Test:** `review/regressions/test_review_K-17_wide_extraction_128.cpp`.

### K-18: Boost.Random `uniform_int_distribution` drops the lower bound for power-of-engine ranges

- **Members:** L02-F1-02 (S1 soundness; upstream random), L06-F1-02 (S1 soundness; upstream random).
- **Severity:** S1.
- **Root cause:** `libs/random/include/boost/random/uniform_int_distribution.hpp:120-124`, reached from
  `inc/random.hpp:141` and `:147`.
- **Explanation:** In `generate_uniform_int`, the early return taken when the destination range is an
  integer power of the engine's range returns `result` without adding `min_value`. For `std::mt19937`
  (2^32 values) a `u128`/`i128` range of exactly 2^64 or 2^96 values yields draws in `[0, 2^64)`
  instead of `[a, b]`. For a bounded type the same path yields values outside the domain, which the
  bounded constructor rejects, so a power-sized default range throws `std::domain_error` on every draw.
- **Affected:** `boost::random::uniform_int_distribution<T>` for `u128`, `i128` and bounded types (and
  any Boost.Random user with such a range); all host configs.
- **Fix belongs:** in Boost.Random `uniform_int_distribution.hpp:123-124`: add `min_value` on that
  return, as the other returns do.
- **Depends on:** nothing open since the 2026-12-14 scope decision; the bounded manifestation alone is S2.
- **Repro:** `review/verdicts/L02-F1-02/min.cpp`, `review/verdicts/L06-F1-02/min.cpp`.
  **Test:** `review/regressions/test_review_K-18_uniform_int_power_range.cpp`.

---

## S2

### K-19: `from_chars` wrappers assign `value = T{result}` unconditionally

- **Members:** HX-02 (S2 invariant), L01-F1-06 (S2 invariant), L01-F2-01 (S2 completeness).
- **Severity:** S2.
- **Root cause:** `inc/charconv.hpp:28` (integer overload) and `:49` (float overload).
- **Explanation:** Both overloads parse into a zero-initialized temporary and then assign
  `value = T{result}` whatever `r.ec` says. A failed parse therefore overwrites the caller's value
  with 0 (HX-02, L01-F1-06), where `std::from_chars` leaves it unmodified. For a bounded target the
  same assignment constructs from 0 (failed parse) or from an in-basis value outside `[Min, Max]`
  (successful parse of `"300"` into `bounded_uint<0, 100>`), and the bounded constructor throws
  `std::domain_error` instead of returning `invalid_argument` or `result_out_of_range` (L01-F2-01).
- **Affected:** integer and float `from_chars` on every safe type and bounded type; all host configs.
- **Fix belongs:** in both overloads: assign only when `r.ec == std::errc{}`, and for bounded targets
  map a parsed value outside the domain to `result_out_of_range` without constructing.
- **Depends on:** Q-06 (HX-02, L01-F1-06; the float underflow rows depend on it too). L01-F2-01's
  third sub-case (in-basis value outside the domain) depends on Matt not wanting the throw.
- **Notes:** `test/test_unsigned_bounded_charconv.cpp:322-370` and
  `test/test_signed_bounded_charconv.cpp:342-406` assert the throw this cluster calls a bug, so the
  Q-06 premise "no test pins either option" was false. Those tests change with the fix.
- **Repro:** `review/verdicts/HX-02/min.cpp`, `review/verdicts/L01-F1-06/min.cpp`, `review/verdicts/L01-F2-01/min.cpp`.
  **Test:** `review/regressions/test_review_K-19_from_chars_failure.cpp`.

### K-20: `abs_diff`, `div_ceil`, `next_multiple_of` are `noexcept` but call throwing operators

- **Members:** L05-F2-05 (S2 completeness). Cross reference: L06-F3-05 (second table; primary K-21),
  L06-F3-03 (terminate rows; primary K-10).
- **Severity:** S2.
- **Root cause:** `inc/integer_utilities.hpp:167` (`abs_diff`), `:173` (`div_ceil`), `:198` (`next_multiple_of`).
- **Explanation:** The three functions are declared `noexcept` but evaluate the type's own operators.
  A signed `abs_diff` that overflows, a zero divisor, or a `next_multiple_of` product above MAX throws
  inside the `noexcept` frame and calls `std::terminate`, so the default types, `sat_` types and
  throwing handlers never deliver the documented exception.
- **Affected:** the three functions on all integer safe types and policy forms; all host configs.
- **Fix belongs:** drop `noexcept` (or make it conditional on the policy) on the three declarations.
- **Depends on:** Q-11 answer: option (b) removes the zero-divisor rows, option (c) all rows.
  Discrepancy D-15 is this cluster.
- **Repro:** `review/verdicts/L05-F2-05/min.cpp`. **Test:** `review/regressions/test_review_K-20_utilities_noexcept.cpp`.

### K-21: `div_ceil`/`next_multiple_of` hold the quotient, remainder and increment as bounded `T`

- **Members:** L06-F3-05 (S2 completeness; first table. Its second table belongs to K-20).
- **Severity:** S2.
- **Root cause:** `inc/integer_utilities.hpp:184-185` and `:193` (and `:200` through `div_ceil`).
- **Explanation:** `div_ceil` computes `a / b`, `a % b`, `static_cast<T>(0)` and `T{0 or 1}` as
  values of `T`. For `bounded_uint<Min, Max>` with `Min >= 1` at least one of these is outside the
  domain on every call (the remainder 0, the constant 0, the increment 0 or 1), so the bounded
  constructor throws even when the exact result is inside `[Min, Max]`. With the `noexcept` of K-20
  the process terminates: no `div_ceil` or `next_multiple_of` call on such a type returns.
- **Affected:** `bounded_uint<Min, Max>` with `Min >= 1` (the docs' own `bounded_uint<1, 31>`); all host
  configs, runtime and constant evaluation.
- **Fix belongs:** in `div_ceil`: compute on the underlying values and construct `T` once from the
  final result.
- **Depends on:** a ruling that these utilities are not meant for `bounded_uint` with `Min > 0`.
- **Repro:** `review/verdicts/L06-F3-05/min.cpp`. **Test:** `review/regressions/compile_review_K-21_bounded_div_ceil.cpp`.

### K-22: Cooked literal operators take `unsigned long long`, so GCC passes tokens of 2^64 or more modulo 2^64

- **Members:** L03-F1-02 (S2 soundness; GCC only).
- **Severity:** S2.
- **Root cause:** `inc/literals.hpp:28-66` and the signed operators after `:84`.
- **Explanation:** `_u8` to `_u64` and `_i8` to `_i64` are cooked operators with an
  `unsigned long long` parameter. GCC accepts a token that does not fit (with a default-on warning)
  and passes it modulo 2^64, so `18446744073709551617_u8` checks 1 and returns 1 with no error. Clang
  rejects the token.
- **Affected:** the eight cooked integer literals on GCC (7 confirmed); Clang is not affected.
- **Fix belongs:** in `inc/literals.hpp`: use raw or template literal operators that see the token
  text (as `_u128` does), so an oversized token reaches the overflow check.
- **Depends on:** a ruling that unrepresentable tokens are the compiler's responsibility would make it
  INTENDED with a doc note; counting GCC's warning as detection would make it S3.
- **Repro:** `review/verdicts/L03-F1-02/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-22_literal_beyond_u64.cpp`.

### K-23: Windows intrinsic `i64` multiplication passes 0 to `on_error` instead of the wrapped product

- **Members:** L05-F1-01 (S2 soundness; needs-msvc-confirmation).
- **Severity:** S2.
- **Root cause:** `inc/detail/signed_integer_basis.hpp:1676-1725` (the `BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN`/`_X86_INTRIN` branch).
- **Explanation:** On the cl.exe intrinsic branch an overflowing `i64` multiplication on a handler type
  hands 0 to `on_error` as the fallback instead of the wrapped product, so the documented
  `wrapping_handler` returns 0. Confirmed only by forcing the branch on GCC/Clang and in an i386
  container; no cl.exe run.
- **Affected:** `basic_i64<H>` (handler types) on MSVC x64 and x86.
- **Fix belongs:** in that branch: pass the low 64 bits of the product (as the builtin branch does) as
  the fallback.
- **Depends on:** a cl.exe build of `min.cpp` printing `ok` would make it NOT-REPRODUCED.
- **Repro:** `review/verdicts/L05-F1-01/min.cpp`. **Test:** `review/regressions/test_review_K-23_handler_i64_mul_wrap.cpp`.

### K-24: `is_true_zero` compares with 0.0, so a DAZ subnormal divisor is classified as a zero divisor

- **Members:** L12-F1-01 (S2 completeness).
- **Severity:** S2.
- **Root cause:** `inc/detail/float_basis.hpp:480`.
- **Explanation:** On GCC and Clang `is_true_zero` is `val == T{}`. With DAZ set the comparison reads a
  subnormal as zero, so finite nonzero / subnormal is reported as `divide_by_zero`
  (`std::domain_error` "Division by zero") instead of overflow or underflow. verification.adoc:111
  names DAZ as the reason for a true-zero test.
- **Affected:** f32, f64 division, all policies, with DAZ-only mode (x86 MXCSR.DAZ, aarch64 FPCR.FIZ
  with FEAT_AFP); all host configs on this M-series host.
- **Fix belongs:** in `is_true_zero`'s non-Intel branch: a bit-pattern test that does not depend on the
  FP environment.
- **Depends on:** if verification.adoc:111 is meant for Intel compilers only, doc S4.
- **See also:** K-14 (the Intel branch; fixing this one with a bit test exposes K-14 on every compiler).
- **Repro:** `review/verdicts/L12-F1-01/min.cpp`. **Test:** `review/regressions/test_review_K-24_daz_subnormal_divisor.cpp`.

### K-25: Float operators read operands through a by-value conversion that quiets sNaN on i686 at `-O0`

- **Members:** L12-F2-01 (S2 completeness; i686 only).
- **Severity:** S2.
- **Root cause:** `inc/detail/float_basis.hpp:843-844` (and the same operand reads in the other binary operators).
- **Explanation:** The operators read their operands with `static_cast<BasisType>(lhs)`, a call to the
  conversion function. On 32-bit x86 the ABI returns `float`/`double` in the x87 register, and loading
  a signaling NaN there quiets it. Unoptimized builds keep the call, so the classifier sees a quiet NaN
  and reports `nan_operation` instead of `invalid_operation`; optimized builds inline it and are correct.
- **Affected:** f32, f64 on i686 with SSE2 math (`FLT_EVAL_METHOD` 0), GCC 14 and Clang 19 at `-O0`
  (and `-O2 -fno-inline`).
- **Fix belongs:** in `float_basis.hpp`: read `basis_` directly inside the operators (they are friends
  or members) instead of through the conversion function.
- **Depends on:** if simd.adoc:340's x87 note is meant for every 32-bit x86 build, doc S4.
- **Repro:** `review/verdicts/L12-F2-01/min.cpp`. **Test:** `review/regressions/test_review_K-25_snan_operand_i686.cpp`.

### K-26: Clang compile-assert link mode leaves an undefined symbol that a shared library accepts

- **Members:** L05-F2-03 (S2 completeness; Clang).
- **Severity:** S2.
- **Root cause:** `inc/detail/compile_assert.hpp:128-141` (the failure function is declared with the
  `error` attribute and never defined).
- **Explanation:** When Clang cannot report the `error` attribute at compile time (the operation is in
  a `try` block or a local with a destructor is live), the call to `_compile_assert_fail_N` survives as
  an undefined symbol. An executable fails to link, as the docs say, but an ELF shared library links
  with no output; loading it fails with `RTLD_NOW`, and with lazy binding the operation ends the process
  instead of throwing.
- **Affected:** Clang 18, 20, 21, 23 with `BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT`, shared libraries
  (Linux default link; macOS with `-undefined dynamic_lookup`).
- **Fix belongs:** in `compile_assert.hpp`: make the Clang report a compile error in every shape, or do
  not emit the check where Clang can only defer it to the linker.
- **Depends on:** a ruling that such a library does not "build" (users are expected to link with
  `-z defs`) would make it S3 plus a doc gap.
- **See also:** K-54 (same Clang reporting path).
- **Repro:** `review/verdicts/L05-F2-03/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-26_clang_try_block_assert.cpp`.

### K-27: Charconv float `to_chars` size precheck is too large (spurious `value_too_large`)

- **Members:** L01-F2-04 (S2 completeness; upstream charconv).
- **Severity:** S2.
- **Root cause:** `libs/charconv/src/to_chars_float_impl.hpp:550-555` (general/fixed: requires
  `max_digits10` bytes), `include/boost/charconv/detail/buffer_sizing.hpp:22-35`,
  `libs/charconv/src/to_chars.cpp:334-338` (scientific), `to_chars_float_impl.hpp:252-263` (hex).
- **Explanation:** Without a precision, the prechecks require the worst-case length instead of the
  length of the shortest representation. `to_chars(buf, buf + 16, f64{1.0})` returns `value_too_large`
  although "1" fits. Most exact-fit buffers are rejected in all four formats.
- **Affected:** `to_chars` of `f32`, `f64`, `bounded_float` without a precision; all host configs.
- **Fix belongs:** in Boost.Charconv: compute the shortest output first and compare its length with the
  buffer.
- **Depends on:** a statement that shortest-form `to_chars` requires `max_digits10` bytes would make it
  INTENDED with a doc note.
- **See also:** K-15 (the same prechecks undercount in other branches). Kept separate: the fix sites
  and the harm differ.
- **Repro:** `review/verdicts/L01-F2-04/min.cpp`. **Test:** `review/regressions/test_review_K-27_float_to_chars_exact_fit.cpp`.

### K-28: Charconv hex `to_chars` keeps the sign bit in the exponent field

- **Members:** L01-F3-02 (S2 soundness; upstream charconv).
- **Severity:** S2.
- **Root cause:** `libs/charconv/src/to_chars_float_impl.hpp:227-230` (`extract_exp`) and `:366`.
- **Explanation:** `extract_exp` returns `bits >> significand_bits`, which keeps the sign bit, so the
  subnormal test `exponent == 0` is false for a negative subnormal. It takes the normal branch, gains the
  implicit leading 1, and the later correction strips only the sign: every negative subnormal prints
  as another number (`-0x1p-1074` prints as `-1.0000000000001p-1023`) with success.
- **Affected:** `to_chars(..., chars_format::hex)` of negative subnormal `f32`, `f64`, `bounded_float`;
  all host configs.
- **Fix belongs:** in Boost.Charconv `extract_exp`: mask the exponent field after the shift.
- **Depends on:** a ruling that correct output is whatever Charconv writes. Validator rated S2 because no
  detection promise covers `to_chars`.
- **Repro:** `review/verdicts/L01-F3-02/min.cpp`. **Test:** `review/regressions/test_review_K-28_hex_to_chars_negative_subnormal.cpp`.

### K-29: Int128 `operator>>` reads a whole token and puts back the rest

- **Members:** L02-F2-03 (S2 completeness; upstream int128).
- **Severity:** S2.
- **Root cause:** `libs/int128/include/boost/int128/iostream.hpp:51` (reads a whitespace-delimited token)
  and `:123-126` (puts back the unconsumed characters one at a time).
- **Explanation:** For `"1,2,3"` the extractor reads the whole token, parses `1` and puts back `,2,3`.
  A stream buffer that cannot back up that far (a FIFO, or a regular file through libc++'s `filebuf`)
  fails `putback`, which sets badbit in the middle of valid input. `u64` and the builtins read all of it.
- **Affected:** `u128`, `i128` extraction from `std::ifstream` (libc++ regular file; FIFO on both
  libraries) or any stream buffer with a short putback area; all host configs.
- **Fix belongs:** in Int128 `iostream.hpp`: read with `sgetc`/`snextc` one character at a time and stop
  at the first non-digit, as `num_get` does, instead of reading a token and putting back.
- **Depends on:** a statement that 128-bit extraction supports only whitespace-delimited tokens.
- **Repro:** `review/verdicts/L02-F2-03/min.cpp`. **Test:** `review/regressions/test_review_K-29_extraction_128_putback.cpp`.

---

## S3

### K-30: Constant-evaluated branches use a raw `throw`, so `-fno-exceptions` builds fail

- **Members:** HX-03 (S3 api).
- **Severity:** S3.
- **Root cause:** the `if (std::is_constant_evaluated()) { throw ...; }` branches, for example
  `inc/detail/unsigned_integer_basis.hpp:631`, `:639`, `:864`, `inc/detail/signed_integer_basis.hpp:628`,
  `:636`, `:2099`, and the bounded constructors (`inc/bounded_integers.hpp:145`).
- **Explanation:** These branches throw directly instead of through `BOOST_SAFE_NUMBERS_THROW_EXCEPTION`.
  With `-fno-exceptions` a `throw` expression is ill-formed, so every arithmetic operator fails to
  compile, on GCC and Clang. Conversions, comparisons and `checked_*` compile.
- **Affected:** every arithmetic operator on every type, `-fno-exceptions`, GCC and Clang.
- **Fix belongs:** in those branches: use a construct that is a compile error only when evaluated
  (for example a call to a non-constexpr function) when exceptions are disabled.
- **Depends on:** a statement that `-fno-exceptions` is unsupported would make it doc S4
  (`examples/strict_arithmetic.cpp:36`).
- **Repro:** `review/verdicts/HX-03/min.cpp`. **Test:** `review/regressions/compile_review_K-30_no_exceptions.cpp`.

### K-31: Safe integer types are not structural, so they cannot be bounds

- **Members:** L06-F1-01 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/detail/unsigned_integer_basis.hpp:55-57` and `inc/detail/signed_integer_basis.hpp:55-57`
  (`basis_` is a private member).
- **Explanation:** A class type used as a non-type template argument must be structural, which needs
  all non-static data members public. `basis_` is private, so `bounded_uint<u8{0}, u8{100}>` is
  ill-formed although `valid_bound` and `raw_value` (`inc/detail/type_traits.hpp:281-316`) accept safe
  types and Q-15 makes them required.
- **Affected:** `bounded_uint`, `bounded_int` with any safe integer bound; all compilers.
- **Fix belongs:** make the basis types structural (a public data member, or a structural wrapper for
  bounds) as Q-15 requires.
- **Depends on:** Q-15 answer. If narrowed to option (a), doc S4.
- **Repro:** `review/verdicts/L06-F1-01/min.cpp`. **Test:** `review/regressions/compile_review_K-31_safe_type_bounds.cpp`.

### K-32: `bounded_uint`/`bounded_int` constructor from `underlying_type` accepts `bool`

- **Members:** L03-F1-05 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/bounded_integers.hpp:157` and `:747`.
- **Explanation:** The bounded types take `underlying_type` by value, so `bool` converts implicitly
  and `bounded_uint<0, 10>{true}` compiles. The basis types reject `bool` with a constrained
  constructor (`inc/detail/unsigned_integer_basis.hpp:65-70`) that the bounded types do not mirror.
- **Affected:** `bounded_uint`, `bounded_int`; all compilers.
- **Fix belongs:** add the same `bool`-rejecting constructor to both bounded types.
- **Depends on:** a ruling that "safe integer" in design.adoc:244 excludes bounded types.
- **Repro:** `review/verdicts/L03-F1-05/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-32_bounded_from_bool.cpp`.

### K-33: No conversion between two safe integer types

- **Members:** L03-F4-01 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/detail/unsigned_integer_basis.hpp:63`, `:72-75`; `inc/detail/signed_integer_basis.hpp:63`, `:72-75`.
- **Explanation:** The only converting constructor takes the type's own basis and the conversion
  operator targets only fundamental types, so `static_cast<u32>(u16{5})` (and every other safe to safe
  direction) does not compile. Two examples in signed_integers.adoc are rejected; Q-17 requires them.
- **Affected:** all safe integer pairs; all compilers.
- **Fix belongs:** add explicit checked conversions between safe integer types (C.CONV.SAFE2SAFE.1).
- **Depends on:** Q-17 answer. Reversal to option (a) makes it doc S4. Discrepancy D-03 is this cluster.
- **Repro:** `review/verdicts/L03-F4-01/min.cpp`. **Test:** `review/regressions/compile_review_K-33_safe_to_safe_cast.cpp`.

### K-34: `numeric_limits` drops `has_denorm`/`has_denorm_loss` from C++23 on

- **Members:** L03-F4-04 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/limits.hpp:37-40` (and the three other copies of the guard, for example `:104`).
- **Explanation:** The members are compiled only before C++23, presumably to avoid deprecation
  warnings. The basis types' specializations still have them, and limits.adoc lists both, so generic
  code that reads them breaks under `-std=c++23`.
- **Affected:** every safe type's `numeric_limits` under C++23 and later.
- **Fix belongs:** keep the members and silence the deprecation locally, or document their absence.
- **Depends on:** a ruling that the omission is deliberate makes it doc S4 (limits.adoc:68-70, :116-117).
- **Repro:** `review/verdicts/L03-F4-04/min.cpp`. **Test:** `review/regressions/compile_review_K-34_limits_has_denorm_cxx23.cpp`.

### K-35: `byteswap` on `i128` calls `boost::core::byteswap`, which rejects `int128`

- **Members:** L02-F1-01 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/bit.hpp:343-344` (static assertion in `boost/core/bit.hpp:927`).
- **Explanation:** `byteswap` is declared for every non-bounded integer type but calls
  `boost::core::byteswap` with the underlying `int128::int128`, which Core rejects; `u128` works only
  because of an Int128 overload. `to_be`, `from_be`, `to_be_bytes` and `from_be_bytes` fail with it.
- **Affected:** `i128` and its policy forms; all compilers.
- **Fix belongs:** in `inc/bit.hpp`: route `i128` to `boost::int128::byteswap` (through `uint128`) like the device branch does.
- **Depends on:** a statement that 128-bit signed byte swapping is unsupported (doc S4).
- **See also:** K-36.
- **Repro:** `review/verdicts/L02-F1-01/min.cpp`. **Test:** `review/regressions/compile_review_K-35_i128_byteswap.cpp`.

### K-36: `bitswap` on signed types calls the unsigned-only `bitswap_impl`

- **Members:** L02-F1-03 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/bit.hpp:424` (call) and `:389` (`bitswap_impl` constrained to unsigned).
- **Explanation:** `bitswap` accepts every non-bounded integer type but passes the signed underlying
  value to `bitswap_impl<fundamental_unsigned_integral>`, so no signed type (i8 to i128) compiles.
- **Affected:** all signed safe types; all compilers.
- **Fix belongs:** in `bitswap`: convert to the unsigned type of the same width before the call and back after.
- **Depends on:** a statement that `bitswap` is unsigned-only (then bit.adoc:174 and the constraint are too wide).
- **Repro:** `review/verdicts/L02-F1-03/min.cpp`. **Test:** `review/regressions/compile_review_K-36_signed_bitswap.cpp`.

### K-37: `div_ceil` applies `^` to signed safe types

- **Members:** L09-F1-01 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/integer_utilities.hpp:189` (`(r ^ b) > static_cast<T>(0)`).
- **Explanation:** The signed branch uses `^` on `T`, but bitwise operators are deleted for signed safe
  types (`inc/detail/signed_integer_basis.hpp:132`), so `div_ceil` and `next_multiple_of` do not compile
  for any signed type, `sat_`, handler or `bounded_int`.
- **Affected:** all signed safe types and `bounded_int`; all compilers.
- **Fix belongs:** in that line: compare signs on the underlying values.
- **Depends on:** a statement that the two utilities are unsigned-only.
- **Repro:** `review/verdicts/L09-F1-01/min.cpp`. **Test:** `review/regressions/compile_review_K-37_signed_div_ceil.cpp`.

### K-38: `shr<overflow_policy::widen>` is accepted and routed to `UNREACHABLE`

- **Members:** L04-F2-04 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/detail/unsigned_integer_basis.hpp:3043-3049` (entry point) and `:2408` (helper `else`).
- **Explanation:** The `shr` entry point accepts any policy; `widen` reaches the helper's
  `BOOST_SAFE_NUMBERS_UNREACHABLE` when the count is at least the width. Q-14 says `shr<widen>` must
  not compile, as `sub`, `div` and `mod` with `widen` do not.
- **Affected:** `shr<overflow_policy::widen>` on all unsigned types; all compilers.
- **Fix belongs:** a `static_assert` (or constraint) on `shr` rejecting `widen`.
- **Depends on:** reading "valid user code" as anything accepted without a diagnostic would make it S1.
- **See also:** K-07.
- **Repro:** `review/verdicts/L04-F2-04/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-38_shr_widen.cpp`.

### K-39: `simd.hpp` uses `raw_lanes`, declared only by the array backend

- **Members:** L08-F1-01 (S3 api).
- **Severity:** S3.
- **Root cause:** `inc/detail/simd/signed_ops.hpp:78`; `raw_lanes` is declared only at
  `inc/detail/simd/array_backend.hpp:62` inside `#ifndef BOOST_SAFE_NUMBERS_HAS_STD_SIMD`.
- **Explanation:** With the std::simd backend selected (GCC 16, `-std=c++26`, x86-64), the shared
  template `scalar_signed_result` names an undeclared function and GCC rejects the header
  (`-Wtemplate-body`). The documented std::simd backend cannot be built.
- **Affected:** GCC 16 with `-std=c++26` on x86-64 (the only std::simd configuration); not testable on
  this arm64 host (`gcc16-cxx26` n/a).
- **Fix belongs:** declare `raw_lanes` (or an equivalent) for the std::simd backend, or move the shared
  template to use a backend-neutral accessor.
- **Depends on:** nothing open.
- **Repro:** `review/verdicts/L08-F1-01/min.cpp`. **Test:** `review/regressions/compile_review_K-39_std_simd_backend.cpp`.

### K-40: Compile-assert guard on a 128-bit class object is never constant

- **Members:** L02-F2-01 (S3 diagnostics), L05-F2-02 (S3 diagnostics).
- **Severity:** S3.
- **Root cause:** the guard forms at `inc/detail/unsigned_integer_basis.hpp:696`, `:718`, `:1749`, `:1804`,
  `:1933`, `:1988` and `inc/detail/signed_integer_basis.hpp:2229`, `:2234`, `:2359`, `:2524`, `:2529`,
  `:2658`; `inc/integer_utilities.hpp:180`.
- **Explanation:** `__builtin_constant_p` is 0 for a class object and for a call of a comparison
  operator on it, on GCC and Clang. These sites pass the `int128` operand or a comparison on it, so the
  guard is false for every 128-bit input: a constant zero divisor, MIN / -1, MIN % -1 and `u128`
  addition overflow are never diagnosed, although GCC folds them to an unconditional throw. Sites
  that pass a precomputed `bool` (128-bit subtraction, multiplication, shifts) do fire.
- **Affected:** `u128`, `i128`, all policy forms, GCC and Clang with the macro.
- **Fix belongs:** at those sites: guard on a precomputed `bool` or on the two 64-bit words for the
  128-bit basis.
- **Depends on:** a statement that "best-effort" (compile_time_checks.adoc:85) covers whole widths
  (then doc S4).
- **See also:** K-41 (a function call in the guard, Clang).
- **Repro:** `review/verdicts/L02-F2-01/min.cpp`, `review/verdicts/L05-F2-02/min.cpp`.
  **Test:** `review/regressions/compile_fail_review_K-40_ca_u128_div_by_zero.cpp`.

### K-41: Compile-assert MIN / -1 guard contains a `numeric_limits` call that Clang does not fold

- **Members:** L11-F4-01 (S3 diagnostics; Clang).
- **Severity:** S3.
- **Root cause:** `inc/detail/signed_integer_basis.hpp:2234` and `:2529` (guard chosen at `inc/detail/compile_assert.hpp:123`).
- **Explanation:** With no operand list the guard is `__builtin_constant_p(condition)`, and the
  condition calls `std::numeric_limits<B>::min()`. Clang answers 0 for any expression containing a
  call, so the MIN / -1 and MIN % -1 checks are never emitted; the page's own example
  `i32{INT32_MIN} / i32{-1}` builds on Clang. GCC diagnoses it.
- **Affected:** `i8` to `i64`, every policy form, Clang 18, 21, 23.
- **Fix belongs:** at those two sites: name the operands in the guard (as `:2229` does) or precompute the condition.
- **Depends on:** if "catches the common cases" (:90) leaves whole rows open on Clang, doc S4.
- **See also:** K-40 (same `__builtin_constant_p` limitation, different operand form).
- **Repro:** `review/verdicts/L11-F4-01/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-41_ca_clang_min_div.cpp`.

### K-42: Compile-assert signed division and modulo by zero have no handler exemption

- **Members:** L04-F1-03 (S3 diagnostics).
- **Severity:** S3.
- **Root cause:** `inc/detail/signed_integer_basis.hpp:2229` and `:2524`.
- **Explanation:** The unsigned helpers wrap the zero-divisor check in `if constexpr (!is_user_handler_v<Policy>)`
  (`inc/detail/unsigned_integer_basis.hpp:1747`, `:1931`); the signed helpers assert unconditionally.
  A signed handler type divided by a constant zero is a build error (GCC) or link error (Clang),
  although handler types are exempt and the handler defines the result
  (`test/test_user_defined_handler.cpp:186` relies on it in constant evaluation).
- **Affected:** `basic_i8<H>` to `basic_i64<H>` (and `basic_i128<H>` in constexpr on GCC), GCC and Clang with the macro.
- **Fix belongs:** add the same `!is_user_handler_v<Policy>` guard at the two signed sites.
- **Depends on:** a statement that policies.adoc:195 covers only the overflow checks.
- **Repro:** `review/verdicts/L04-F1-03/min.cpp`. **Test:** `review/regressions/test_review_K-42_ca_handler_signed_division.cpp`.

### K-43: Compile-assert guard on the condition fires when a bounded domain proves the violation

- **Members:** L06-F2-01 (S3 diagnostics).
- **Severity:** S3.
- **Root cause:** the sites that pass no operand list, which guard on `__builtin_constant_p(condition)`:
  `inc/detail/unsigned_integer_basis.hpp:2257`, `:2383` (shifts), `:1225`, `:1560`, and the signed
  `+ - *` sites (`inc/detail/signed_integer_basis.hpp:738` and the others listed in the K-48 entry).
- **Explanation:** A range is enough to make a condition constant. When `assume_domain()` tells the
  optimizer that a `bounded_uint<40, 50>` shift count is at least 32, `!overflowed` folds to false and
  the check fires on a runtime count, even in a function nobody calls. The unsigned addition sites,
  which guard on the named operands, never fire from a range.
- **Affected:** shifts on GCC and Clang; subtraction, multiplication and signed addition on Clang;
  bounded counts or user range tests; with the macro, `-O1` and above.
- **Fix belongs:** at those sites: guard on the operands (the `CONST_P(cond, msg, a, b)` form already
  used at `:696`).
- **Depends on:** a statement that range-proven violations are meant to be diagnosed (then doc S4).
- **See also:** K-44 (path-derived constants, not removed by naming operands), K-48 (same sites, false negatives).
- **Repro:** `review/verdicts/L06-F2-01/min.cpp`. **Test:** `review/regressions/test_review_K-43_ca_bounded_shift_count.cpp`.

### K-44: Compile-assert fires on runtime operands fixed by a dominating comparison

- **Members:** L05-F2-01 (S3 diagnostics).
- **Severity:** S3.
- **Root cause:** `inc/detail/compile_assert.hpp:128-141` (the mechanism) at, for example,
  `inc/detail/signed_integer_basis.hpp:2229`.
- **Explanation:** Inside `if (den == i32{0}) { num / den; }` the optimizer knows `den` is 0 on that
  path, so `__builtin_constant_p(rhs_basis)` is true there and the `error` call survives in a branch
  that runs only when the runtime value is 0. The docs promise that runtime operands are never
  diagnosed and recommend runtime operands for testing error paths. The guard at `:2229` already names
  its operand, so naming operands does not remove this case.
- **Affected:** `/`, `%`, shifts, subtraction behind a comparison; GCC and Clang with the macro, `-O1` and above.
- **Fix belongs:** in the mechanism or the docs: the check cannot tell a path-constant from a
  source constant, so compile_time_checks.adoc:15, :91, :98 need to say so, or the check must move to a
  point before jump threading.
- **Depends on:** reading "constant" as "proved by the optimizer at the operation" (then doc S4).
- **Repro:** `review/verdicts/L05-F2-01/min.cpp`. **Test:** `review/regressions/test_review_K-44_ca_dominating_comparison.cpp`.

### K-45: Compile-assert fires behind a guard the optimizer does not fold (128-bit quotient test)

- **Members:** L02-F2-04 (S3 diagnostics).
- **Severity:** S3.
- **Root cause:** `inc/detail/compile_assert.hpp:128-141` at `inc/detail/signed_integer_basis.hpp:1960` (and `inc/detail/unsigned_integer_basis.hpp:1560`).
- **Explanation:** In `if (a <= max / b) { r = a * b; }` with constant 128-bit operands that fail the
  guard, the guard's division is an out-of-line `int128` call that stays a runtime test while the
  product's overflow flag folds to true, so the `error` call survives in a branch that is never
  executed. The 64-bit twin builds because its guard folds.
- **Affected:** `i128` on GCC and Clang (robust), `u128` helpers on Clang; with the macro, `-O1`/`-O2`.
- **Fix belongs:** in the mechanism or the docs: say that a guard the optimizer does not fold does not
  protect the operation (the validator notes the clause cannot hold for opaque guards).
- **Depends on:** a statement that "fires on any provable violation the optimizer cannot remove" is the design.
- **See also:** K-46 (dead arm kept for another reason).
- **Repro:** `review/verdicts/L02-F2-04/min.cpp`. **Test:** `review/regressions/test_review_K-45_ca_unfolded_128bit_guard.cpp`.

### K-46: Compile-assert fires on the unselected arm that GCC 15/16 ASan keeps alive

- **Members:** L05-F2-04 (S3 diagnostics).
- **Severity:** S3.
- **Root cause:** `inc/integer_utilities.hpp:169` (the `a - b` arm of `abs_diff`) through
  `inc/detail/unsigned_integer_basis.hpp:1225`.
- **Explanation:** Under GCC 15 and 16 ASan use-after-scope keeps the `std::strong_ordering` temporary
  of the defaulted `operator<=>` in memory, so the folded comparison is reloaded and the statically
  dead arm survives to expansion with its `error` call. `abs_diff(0_u32, 5_u32)` is a build error.
  User ternaries and `if`/`else` on constants fail the same way. GCC 13 and 14 build.
- **Affected:** GCC 15.0.1, 15.3.1, 16.2 with `-fsanitize=address` and the macro, `-O1` to `-O3`;
  subtraction, division and addition behind relational guards.
- **Fix belongs:** in `compile_assert.hpp`: disable the checks when a sanitizer is active (the Jamfile
  already skips the compile-assert tests there), or document it.
- **Depends on:** a doc statement that the feature is unsupported in sanitizer builds.
- **Repro:** `review/verdicts/L05-F2-04/min.cpp`. **Test:** `review/regressions/test_review_K-46_ca_asan_abs_diff.cpp`.

### K-47: Compile-assert checks on helper parameters depend on GCC's early-inlining budget

- **Members:** L11-F4-02 (S3 diagnostics).
- **Severity:** S3.
- **Root cause:** the checks sit on the parameters of the operator helpers (for example
  `inc/detail/unsigned_integer_basis.hpp:1749`), so they fold only after the helper is inlined.
- **Explanation:** With two or more constant violations in one function, GCC 16 at `-O2`/`-O3` stops
  early-inlining the helper ("growth exceeds --param early-inlining-insns") and the guard never sees a
  constant. The page's own `BOOST_TEST_THROWS(x / u32{0U}, ...)` written twice builds and throws at
  runtime. GCC 13 to 15 lose the shift and `u8 +` forms the same way.
- **Affected:** GCC 13.3, 14.2, 15.0.1, 16.2 at `-O2`/`-O3` (more at `-Os`, `-Oz`, `-Og`); all types.
- **Fix belongs:** in the docs (the check cannot see through the inliner's decisions) or by forcing
  inlining of the helpers when the macro is on.
- **Depends on:** if "best-effort" (:85) covers inlining decisions, doc S4.
- **Repro:** `review/verdicts/L11-F4-02/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-47_ca_two_violations.cpp`.

### K-48: Compile-assert condition guards on overflow-builtin results are not folded by GCC 11 to 13

- **Members:** L11-F4-03 (S3 diagnostics).
- **Severity:** S3.
- **Root cause:** the sites that guard on the condition derived from an overflow builtin:
  `inc/detail/signed_integer_basis.hpp:738`, `:760`, `:1367`, `:1389`, `:1960`, `:1982`;
  `inc/detail/unsigned_integer_basis.hpp:1225`, `:1245`, `:1560`, `:1580`.
- **Explanation:** compile_assert.hpp:104-108 already says GCC before 13 does not fold
  `__builtin_constant_p` of a value derived from an overflow builtin and that naming the raw operands
  fixes it, but only the unsigned addition sites name them. GCC 11 and 12 miss signed `+ - *` and
  unsigned `- *`; GCC 13.3 (Ubuntu 24.04) misses signed `+ -` through a VRP effect (`-fno-tree-vrp`
  restores it). The validator calls these two mechanisms; both are fixed at the same sites.
- **Affected:** GCC 11.5, 12.5, 13.3 at `-O2`/`-O3`/`-Os`; not GCC 14 or 16.
- **Fix belongs:** at those sites: pass the operands to `CONST_P` (the form at `:696`), which also
  addresses K-43.
- **Depends on:** if "best-effort" (:85) outranks :89 and :92, doc S4.
- **Repro:** `review/verdicts/L11-F4-03/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-48_ca_signed_add_overflow.cpp`.

### K-49: Int128 `std::format` parser rejects `L`, dynamic width and `c`

- **Members:** L01-F3-04 (S3 api; upstream int128), L02-F2-02 (S3 api; upstream int128).
- **Severity:** S3.
- **Root cause:** `libs/int128/include/boost/int128/format.hpp:157-188` (`parse_impl`, throw at `:186`);
  `fmt_format.hpp:53-195` for {fmt}. safe_numbers forwards at `inc/format.hpp:21-31`.
- **Explanation:** The hand-written parser accepts only `b B o d x X` after the width and throws
  `std::format_error` for anything else, including the documented locale modifier `L`, a width taken
  from an argument and type `c`, all of which `u8` to `u64` accept. With a literal format string the
  throw becomes a compile error.
- **Affected:** `u128`, `i128` with `std::format`, `std::vformat` and {fmt}; all host configs.
- **Fix belongs:** in Int128 `parse_impl`: accept `L`, `{}`/`{n}` widths and `c` as the standard
  integer formatter does.
- **Depends on:** a statement that format.adoc's specifier list covers only builtin-backed types (doc S4).
- **Repro:** `review/verdicts/L02-F2-02/min.cpp`, `review/verdicts/L01-F3-04/min.cpp`.
  **Test:** `review/regressions/test_review_K-49_format_128_specs.cpp`.

### K-50: Int128 format width parser overflows `int`

- **Members:** L01-F3-01 (S3 ub; upstream int128).
- **Severity:** S3.
- **Root cause:** `libs/int128/include/boost/int128/format.hpp:60` and `:151-155` (`int padding_digits`
  accumulates without a bound); `fmt_format.hpp:151`.
- **Explanation:** A width of 2^31 or more makes `padding_digits * 10 + d` overflow `int`. The wrapped
  width is used, or `std::length_error` is thrown, instead of `std::format_error`.
- **Affected:** `u128`, `i128` with a runtime format string; GCC and Clang (UBSan reports it).
- **Fix belongs:** in Int128's width parser: bound the accumulated width and throw `format_error` past it.
- **Depends on:** the validator lowered it to S3 because only malformed runtime format strings reach it.
- **Repro:** `review/verdicts/L01-F3-01/min.cpp`. **Test:** `review/regressions/test_review_K-50_format_width_overflow.cpp`.

### K-51: Charconv float `to_chars` precision arithmetic overflows `int`

- **Members:** L01-F3-03 (S3 ub; upstream charconv).
- **Severity:** S3.
- **Root cause:** `libs/charconv/include/boost/charconv/detail/dragonbox/floff.hpp:1530` (also `:1538`,
  `:1556`, `:1560`, `:1623`).
- **Explanation:** With a precision within 6 of `INT_MAX` (scientific) or 309 (fixed), the size
  computation overflows `int`. With a buffer large enough for the text (2 GiB or more) the call returns
  `value_too_large` (GCC build) or success with `"1.5e+00"` (Clang build).
- **Affected:** `to_chars(..., fmt, precision)` on `f32`, `f64`, `bounded_float`; observable only with
  buffers of 2 GiB or more; UBSan reports it.
- **Fix belongs:** in Boost.Charconv: do the length arithmetic in a type wide enough for the output
  (`std::size_t` or `long long`), so a buffer that holds the text gets it.
- **Depends on:** a ruling that such precisions are out of contract.
- **Repro:** `review/verdicts/L01-F3-03/min.cpp`. **Test:** `review/regressions/test_review_K-51_to_chars_huge_precision.cpp`.

### K-52: Charconv constexpr integer `to_chars` forms a pointer before its buffer

- **Members:** L01-F1-04 (S3 api; upstream charconv; Clang).
- **Severity:** S3.
- **Root cause:** `include/boost/charconv/detail/to_chars_integer_impl.hpp:384-394`.
- **Explanation:** The base 2 path declares `char buffer[N]` for an N-bit type and steps `end` back one
  past the start when every bit is used. Clang's constant evaluator rejects the pointer to element -1,
  so `constexpr` `to_chars` of `u32{0xFFFFFFFF}` in base 2 is not a constant expression. Runtime output
  is correct; GCC accepts it.
- **Affected:** constexpr `to_chars` base 2 of values with the top bit set, all integer widths, Clang.
- **Fix belongs:** in Boost.Charconv: size the buffer N + 1 or index instead of forming the pointer.
- **Depends on:** a ruling that Q-13 also covers Charconv's constexpr support.
- **Repro:** `review/verdicts/L01-F1-04/min.cpp`. **Test:** `review/regressions/compile_review_K-52_constexpr_to_chars_base2.cpp`.

---

## S4

### K-53: Constant-evaluated unsigned division by zero has a different message than runtime

- **Members:** L04-F2-01 (S4 doc).
- **Severity:** S4.
- **Root cause:** `inc/detail/unsigned_integer_basis.hpp:1878` (and the modulo twin), against
  `div_by_zero_msg` at `:305-357`.
- **Explanation:** The constant-evaluated branch throws "Unsigned division by zero"; the runtime branch
  throws "Unsigned uN division by zero". The add branch's comment calls these duplicated diagnostics,
  so the generic text looks unintended.
- **Affected:** `u8` to `u128` `/` and `%` by zero in constant evaluation (the compile error text).
- **Fix belongs:** use `div_by_zero_msg<BasisType>()` in the constant-evaluated branch too.
- **Depends on:** a statement that the generic text is deliberate (INTENDED).
- **Repro:** `review/verdicts/L04-F2-01/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-53_constexpr_div_message.cpp` (manual check of the diagnostic text).

### K-54: Clang reports a caught compile-assert violation only at a library line

- **Members:** L11-F4-04 (S4 doc).
- **Severity:** S4.
- **Root cause:** `inc/detail/compile_assert.hpp:128-141` (the check lives inside library helpers;
  Clang reports the `error` attribute at the helper's line, with no inlining chain).
- **Explanation:** GCC names the user's line through "inlined from". Clang's compile error names only
  `unsigned_integer_basis.hpp:1749`, and the link-error mode names neither a line nor the precondition,
  although compile_time_checks.adoc:77 promises the report "at the exact call site".
- **Affected:** Clang 21, 23 with the macro.
- **Fix belongs:** in the docs (:77 and :90: qualify the call-site promise for Clang).
- **Depends on:** if :77 describes only the GCC reference behavior, nothing is left.
- **See also:** K-26.
- **Repro:** `review/verdicts/L11-F4-04/min.cpp`. **Test:** `review/regressions/compile_fail_review_K-54_clang_call_site.cpp` (manual check of the diagnostic text).

---

## Finding to cluster index

| Finding | Cluster | | Finding | Cluster | | Finding | Cluster |
|---|---|---|---|---|---|---|---|
| HX-01 | K-01 | | L02-F2-03 | K-29 | | L05-F2-04 | K-46 |
| HX-02 | K-19 | | L02-F2-04 | K-45 | | L05-F2-05 | K-20 |
| HX-03 | K-30 | | L03-F1-01 | K-06 | | L06-F1-01 | K-31 |
| L01-F1-01 | K-04 | | L03-F1-02 | K-22 | | L06-F1-02 | K-18 |
| L01-F1-02 | K-05 | | L03-F1-03 | K-02 | | L06-F2-01 | K-43 |
| L01-F1-03 | K-17 | | L03-F1-05 | K-32 | | L06-F3-01 | K-03 |
| L01-F1-04 | K-52 | | L03-F4-01 | K-33 | | L06-F3-02 | K-02 |
| L01-F1-06 | K-19 | | L03-F4-02 | K-02 | | L06-F3-03 | K-10 (and K-20) |
| L01-F2-01 | K-19 | | L03-F4-04 | K-34 | | L06-F3-04 | K-11 |
| L01-F2-02 | K-03 | | L03-F4-05 | K-02 | | L06-F3-05 | K-21 (and K-20) |
| L01-F2-03 | K-15 | | L04-F1-03 | K-42 | | L07-F1-01 | K-12 |
| L01-F2-04 | K-27 | | L04-F2-01 | K-53 | | L08-F1-01 | K-39 |
| L01-F2-05 | K-16 | | L04-F2-03 | K-07 | | L08-F1-03 | K-13 |
| L01-F3-01 | K-50 | | L04-F2-04 | K-38 | | L09-F1-01 | K-37 |
| L01-F3-02 | K-28 | | L04-F3-01 | K-08 | | L10-F4-01 | K-02 |
| L01-F3-03 | K-51 | | L04-F3-02 | K-09 | | L11-F4-01 | K-41 |
| L01-F3-04 | K-49 | | L05-F1-01 | K-23 | | L11-F4-02 | K-47 |
| L02-F1-01 | K-35 | | L05-F2-01 | K-44 | | L11-F4-03 | K-48 |
| L02-F1-02 | K-18 | | L05-F2-02 | K-40 | | L11-F4-04 | K-54 |
| L02-F1-03 | K-36 | | L05-F2-03 | K-26 | | L12-F1-01 | K-24 |
| L02-F2-01 | K-40 | | | | | L12-F1-02 | K-14 |
| L02-F2-02 | K-49 | | | | | L12-F2-01 | K-25 |

64 findings, 54 clusters.

## Regression test build results

Built on 2026-12-14 with `review/harness/bin/sn-cxx` in gcc-O2 (GCC 16.2) and clang-O2 (Apple Clang 21),
each twice: "plain" (the harness's `-w`) and "warn" (the `test/Jamfile` warning flags with `-Werror`).
Extra flags per test are the ones in `review/regressions/JAMFILE_SNIPPET.txt` (the compile-assert
define, `-fno-exceptions`, `-std=c++23`, `-fsanitize=address`). "Fails" means the test does what a
regression test must do before the fix: a run test exits nonzero or does not build, a compile test is
rejected, a compile-fail test compiles. Logs were kept in the session scratchpad, not in `review/`.

| Cluster | Kind | gcc-O2 plain / warn | clang-O2 plain / warn | Fails today |
|---|---|---|---|---|
| K-01 | run | fails (exit 5) / fails (build: `-Wconversion` at `bounded_integers.hpp:197`) | fails / fails (same) | host |
| K-02 | compile-fail | compiles, 0 diagnostics / same | same / same | host |
| K-03 | run | fails / fails | fails / fails | host |
| K-04 | run | fails / fails | fails / fails | host |
| K-05 | run | fails / fails | fails / fails | host |
| K-06 | run | fails / fails | fails / fails | host |
| K-07 | run | fails / fails | fails / fails | host |
| K-08 | run | fails (static_assert not constant) / same | same / same | host |
| K-09 | compile | rejected (`core/bit.hpp:658` overflow) / same | same / same | host |
| K-10 | run | fails (two checks, then terminate) / same | same / same | host |
| K-11 | run | fails / fails | fails / fails | host |
| K-12 | run | fails / fails | fails / fails | host |
| K-13 | run | fails / fails | fails / fails | host |
| K-14 | run | passes / passes | passes / passes | icpx only: fails in `intel/oneapi` (x86-64 under emulation): segfault at `-O0 -ffp-model=precise`, underflow instead of domain error at `-O2 -ffp-model=strict` |
| K-15 | run | fails / fails | fails / fails | host |
| K-16 | run | fails / fails | fails / fails | host |
| K-17 | run | fails / fails | fails / fails | host |
| K-18 | run | fails / fails | fails / fails | host |
| K-19 | run | fails / fails | fails / fails | host |
| K-20 | run | fails (noexcept checks, then terminate) / same | same / same | host |
| K-21 | compile | rejected / rejected | rejected / rejected | host |
| K-22 | compile-fail | compiles, 0 diagnostics / same | rejected / rejected | GCC only (the finding's scope; Clang rejects the token) |
| K-23 | run | passes / passes | passes / passes | not shown: needs cl.exe x64/x86 |
| K-24 | run | fails / fails | fails / fails | host (DAZ-only mode via FPCR.FIZ) |
| K-25 | run | passes / passes | passes / passes | i686 only: fails in `clion/alpine-i386` (GCC 14.2, `-O0 -msse2 -mfpmath=sse`); passes at `-O2` |
| K-26 | compile-fail | rejected / rejected | compiles, 0 diagnostics / same | Clang only (the finding's scope) |
| K-27 | run | fails / fails | fails / fails | host |
| K-28 | run | fails / fails | fails / fails | host |
| K-29 | run | fails / fails | fails / fails | host |
| K-30 | compile | rejected (`unsigned_integer_basis.hpp:864` throw) / same | same / same | host |
| K-31 | compile | rejected (not structural) / same | same / same | host |
| K-32 | compile-fail | compiles, 0 diagnostics / same | same / same | host |
| K-33 | compile | rejected / rejected | rejected / rejected | host |
| K-34 | compile | rejected (`-std=c++23`) / same | same / same | host |
| K-35 | compile | rejected (`core/bit.hpp:927`) / same | same / same | host |
| K-36 | compile | rejected (`bit.hpp:424`) / same | same / same | host |
| K-37 | compile | rejected (`signed_integer_basis.hpp:132`) / same | same / same | host |
| K-38 | compile-fail | compiles, 0 diagnostics / same | same / same | host |
| K-39 | compile | compiles (array backend) / same | same / same | x86-64 GCC 16 only: fails in `gcc:16` (`--platform linux/amd64`, `-std=c++26`, `-O0` and `-O2`): `'raw_lanes' was not declared` |
| K-40 | compile-fail | compiles, 0 diagnostics / same | same / same | host |
| K-41 | compile-fail | rejected / rejected | compiles, 0 diagnostics / same | Clang only (GCC already rejects) |
| K-42 | run | fails (build) / same | fails (constexpr; link) / same | host |
| K-43 | run | fails (build) / same | same / same | host |
| K-44 | run | fails (build) / same | fails (link) / same | host |
| K-45 | run | fails (build) / same | same / same | host |
| K-46 | run | fails (build, with `-fsanitize=address`) / same | passes / passes | GCC only (the finding's scope: GCC 15/16 ASan) |
| K-47 | compile-fail | compiles, 0 diagnostics / same | same (link mode) / same | host |
| K-48 | compile-fail | rejected (GCC 16) / same | rejected / rejected | GCC 13.3 only: compiles in `clion/ubuntu-arm64` (Ubuntu 13.3.0) at `-O2` and `-O3` |
| K-49 | run | fails / fails | fails / fails | host |
| K-50 | run | fails / fails | fails / fails | host |
| K-51 | run | fails (`value_too_large`) / same | fails (`"1.5e+00"` at precision `INT_MAX`) / same | host |
| K-52 | compile | compiles / compiles | rejected / rejected | Clang only (the finding's scope) |
| K-53 | compile-fail | rejected / rejected | rejected / rejected | manual: today's diagnostic says "Unsigned division by zero", not "Unsigned u32 division by zero" |
| K-54 | compile-fail | rejected, names the user line through "inlined from" / same | rejected, names only `unsigned_integer_basis.hpp:1749` / same | manual: Clang output lacks the call site |

Totals: 54 tests (32 run, 11 compile, 11 compile-fail). 47 fail today on the host (in both compilers,
or in the one compiler the finding names). 4 fail only in a container (K-14, K-25, K-39, K-48). 1
cannot be shown here (K-23, cl.exe). 2 check diagnostic text that b2 cannot read (K-53, K-54); both
show the defect in today's output. No test passes today in a configuration where its cluster
reproduces.

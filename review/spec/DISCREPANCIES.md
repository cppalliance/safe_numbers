# Discrepancies found while extracting the contract

Places where the docs and the code, the docs and the Why3 models, the docs and the tests, or two doc
pages disagree. These are leads for hunters, not findings: nothing here has a reproducer or a verdict.
"Observed" refers to probes under `review/scratch/contract/` (GCC 16.2 and Apple Clang 21, arm64).
Paths: `doc/` = `doc/modules/ROOT/pages/`, `inc/` = `include/boost/safe_numbers/`.

Where a discrepancy depends on an open question, the question is named. Lanes are from PLAN 7.

Status after `/sn-review answers` (2026-12-11): every question is answered. An entry that named a
question now ends with an `After answers` line, which says whether the lead still stands under the
answered contract, is a doc error only, or is not a finding. That line outranks the rest of the
entry. It is not a verdict: nothing here has a reproducer.

---

## D-01: left shift formula rejects representable results
Docs: "Throws `std::overflow_error` if the left shift would move bits past the type width." (doc/unsigned_integers.adoc:458), followed by the formula `bit_width(lhs) + rhs >= digits`.
Code: implements the formula: `raw_rhs >= digits || lhs_width + raw_rhs >= digits` (inc/detail/unsigned_integer_basis.hpp:2250), so `u8{1} << u8{7}` and `u8{0x80} << u8{0}` are errors under every policy; the tests skip that frontier (test/test_unsigned_bitwise_ops.cpp:210).
Suggested lane: L09
How to test: after Q-01 is answered, sweep `u8` and `u16` shifts and compare the error set with the chosen rule; also check the SIMD lanes use the same rule.
After answers (Q-01): resolved, not a finding. The formula is the contract (C.UINT.SHL.1). What remains is any operator, named function, constant evaluation path, SIMD lane or compile-time check that deviates from the formula.

## D-02: construction from bool is a static_assert, not a deleted constructor
Docs: "explicit constexpr unsigned_integer_basis(T) noexcept = delete; // bool prohibited" (doc/unsigned_integers.adoc:62, :319; signed_integers.adoc:62).
Code: a constructor template with `static_assert(dependent_false<T>, ...)` in its body (inc/detail/unsigned_integer_basis.hpp:65-70; inc/detail/signed_integer_basis.hpp:65-70); `std::is_constructible_v<u8, bool>` is true.
Suggested lane: L10
How to test: evaluate `std::is_constructible_v`, `std::constructible_from` and overload resolution with a `bool` argument in an unevaluated context (see Q-09).
After answers (Q-09): the trait result is not a finding (C.API.MECH.1). The `= delete` of the synopsis against the `static_assert` of the code is at most a `doc` item.

## D-03: doc examples convert directly between safe types, which does not compile
Docs: "auto result = static_cast<i32>(a) + b;  // OK: explicit promotion" (doc/signed_integers.adoc:179); also `static_cast<u32>(s)` with `s` an `i32` (:163-165).
Code: the only conversion operators target builtin types (inc/detail/signed_integer_basis.hpp:72-75; inc/detail/unsigned_integer_basis.hpp:72-75); no safe to safe conversion compiles in any direction.
Suggested lane: L03
How to test: compile each doc snippet as written (see Q-17).
After answers (Q-17): the lead stands and is now in contract. Direct `static_cast` between safe integer types is part of the API (C.CONV.SAFE2SAFE.1), so the doc examples are right and the missing conversions are the defect.

## D-04: conversion operators accept bool, character and floating targets
Docs: "The scalar types never convert between signed and unsigned, between `f32` and `f64`, or between integers and floating point" (doc/simd.adoc:203).
Code: the target constraints are `std::is_unsigned_v` and `std::is_signed_v` (inc/detail/type_traits.hpp:26, :29), so `static_cast<bool>(u32)`, `if (u8)`, `static_cast<double>(i64)` and `static_cast<float>(i64)` compile; the narrowing test for a floating target casts `std::numeric_limits<float>::max()` to the integer basis type (inc/detail/signed_integer_basis.hpp:421-423).
Suggested lane: L03
How to test: run `static_cast<float>(i64{x})` and `static_cast<double>(i128{x})` under UBSan (float-cast-overflow) and compare the value with the exact integer; test `static_cast<bool>` at 0, 1, 2 (see Q-05).
After answers (Q-05): the lead stands and is now in contract. These targets are not part of the API: that they compile is an API hole (S3), undefined behavior inside them is S1, and `if (u8)` must not compile (C.CONV.TARGETS.1, C.API.IMPLICIT.1).

## D-05: integer constructors accept any builtin convertible to the basis type
Docs: "There are also no implicit conversions between safe types and builtin types even of the same width." (doc/design.adoc:37).
Code: the constructor takes `BasisType` by value and only `bool` is blocked (inc/detail/unsigned_integer_basis.hpp:63-70), so `u8(300) == 44`, `u32(3.9) == 3`, `i8(-1000) == 24`, `bounded_uint<0U, 100U>(300) == 44` (observed).
Suggested lane: L10
How to test: parenthesized construction and `static_cast<T>(builtin)` from wider, signed, floating and character arguments (see Q-04).
After answers (Q-04): not a finding. The truncation is the caller's builtin conversion (C.UINT.CTOR.2); record it once as a design note.

## D-06: numeric_limits tables disagree with delegation to the basis type
Docs: "`is_modulo` | `false` | Overflow does not wrap (throws instead)" (doc/limits.adoc:121); `max_digits10` 3, 5, 10, 20, 39 and `digits10` 18 for `u64` (:133-141).
Code: every constant is taken from the basis type (inc/limits.hpp:45, :48): `is_modulo == true`, `max_digits10 == 0`, `digits10 == 19` for `u64` (observed).
Suggested lane: L10
How to test: static assertions on every member for every type and policy form (see Q-16).
After answers (Q-16): the code is right and the tables are doc errors (C.LIMITS.INT.2, at most S4).

## D-07: from_chars overwrites the output argument on failure and throws for bounded targets
Docs: "`ec` set to `std::errc{}` on success, `std::errc::invalid_argument` if no valid conversion, or `std::errc::result_out_of_range` if the value overflows" (doc/charconv.adoc:184); nothing about `value`.
Code: `value = T{result};` runs unconditionally with `result` zero-initialized (inc/charconv.hpp:26-28, :47-49); observed: the value becomes 0 on failure, and a bounded target throws `std::domain_error` when 0 or the parsed number is outside its bounds.
Suggested lane: L01 (and L06 for the bounded admission path)
How to test: failed and out-of-range parses into every type family with a nonzero prior value; bounded types whose range excludes 0 (see Q-06).
After answers (Q-06): the lead stands and is now in contract. `from_chars` must match `std::from_chars`: `value` unmodified on failure and no exception, bounded targets included (C.CHARCONV.FROM.3, C.CHARCONV.FROM.4).

## D-08: stream extraction narrows 8-bit input silently and misses a minus after whitespace
Docs: "Attempting to read a negative value into an unsigned safe integer throws `std::domain_error`." (doc/iostream.adoc:17).
Code: only `is.peek() == '-'` is tested before the read, and 8-bit targets are read as 32-bit then `static_cast` to 8 bits (inc/iostream.hpp:34, :40-51); observed: `u8 >> "300"` stores 44, `i8 >> "200"` stores -56, `u32 >> " -5"` stores 4294967291, all without fail bit or exception.
Suggested lane: L01
How to test: extract out-of-range and whitespace-prefixed negative text into every width and policy form; check fail bit, value and exceptions (see Q-07).
After answers (Q-07): the lead stands and is now in contract. The silent 8-bit narrowing and the missed minus after whitespace are S1 candidates, and a bounded target must not throw on invalid text (C.IO.IN.4, C.IO.IN.2).

## D-09: 128-bit literals return wrong values for non-decimal tokens
Docs: "The `_u128` literal accepts an integer-form token, parses the digit string, and throws `std::overflow_error` on overflow or `std::invalid_argument` on invalid input." (doc/literals.adoc:19).
Code: the raw literal token is passed to a base 10 parser and only `EDOM` and `EINVAL` are handled (inc/literals.hpp:68-84, :126-142); observed: `0xFF_u128 == 0`, `1'000_u128 == 1`, `017_u128 == 17`, none throws.
Suggested lane: L03
How to test: hex, octal, binary and digit-separator tokens with `_u128` and `_i128`, at runtime and in constant expressions, against the language value of the token.

## D-10: bounded_uint is not default constructible
Docs: "The value is default-initialized to `Min`." (doc/bounded_uint.adoc:108).
Code: only the `basis_type` and underlying-type constructors exist (inc/bounded_integers.hpp:133-157); `bounded_uint<1U, 10U> x;` is rejected (observed).
Suggested lane: L06
How to test: `std::is_default_constructible_v` for the three bounded types; containers that value-initialize (see Q-18).
After answers (Q-18): doc error only. There is deliberately no default constructor (C.BOUNDED.CTOR.2).

## D-11: safe types cannot be used as bounds
Docs: "The template parameters `Min` and `Max` can be any non-`bool` unsigned type, including the library's own safe unsigned types" (doc/bounded_uint.adoc:28); `bounded_uint<u8{0}, u8{100}>` (doc/random.adoc:113).
Code: the safe types have a private data member and are not structural (inc/detail/unsigned_integer_basis.hpp:55-57); the declaration is rejected by GCC 16 and Clang 21 (observed).
Suggested lane: L06
How to test: instantiate bounded types with `u8`, `i8`, `sat_u8` bounds on each compiler (see Q-15).
After answers (Q-15): the lead stands and is now in contract. Safe types must work as bounds, and their rejection is an API finding (C.BOUNDED.BOUNDTYPES.1).

## D-12: bounded_int and the basis templates accept floating and bool arguments
Docs: "The bounds `Min` and `Max` are non-type template parameters of any signed integer type" (doc/bounded_int.adoc:14).
Code: `valid_signed_bound` and `fundamental_signed_integral` use `std::is_signed_v`, which is true for floating types (inc/detail/type_traits.hpp:29, :302); `bounded_int<-1.0, 1.0>`, `detail::signed_integer_basis<double>` and `detail::unsigned_integer_basis<bool>` compile (observed).
Suggested lane: L10
How to test: instantiate with `float`, `double`, `char`, `wchar_t`, `char8_t`, `bool` and use each operator; look for behavior that differs from the integer contract.
After answers (Q-15): the answer does not address floating bounds. bounded_int.adoc:14 limits the bounds to signed integer types, so the lead stands under C.BOUNDED.BOUNDTYPES.1.

## D-13: bounded_uint page gives other exception types than the code and the other pages
Docs: "`pass:[+]`: Throws `std::overflow_error` if the result exceeds `Max`" (doc/bounded_uint.adoc:178); the `++` entry at :206 names both `std::overflow_error` and `std::domain_error` for the same condition.
Code: `std::overflow_error` only when the basis type overflows, `std::domain_error` when the result leaves `[Min, Max]` (inc/bounded_integers.hpp:266-292, :546-572); doc/bounded_int.adoc:93, probe P10 and test/test_unsigned_bounded_addition.cpp:68-85 agree with the code.
Suggested lane: L06
How to test: for bounds below and at the basis limits, record the exception type of `+ - * ++ --` at each frontier (see Q-10).
After answers (Q-10): the code, bounded_int.adoc and the tests are right. The bounded_uint.adoc entries are doc errors (C.BOUNDED.ARITH.2, at most S4).

## D-14: shl and shr accept overflow_policy::widen and can reach an unreachable marker
Docs: "The `widen` policy is not supported for `shl` or `shr`." (doc/policies.adoc:485).
Code: `shl<Policy>` and `shr<Policy>` forward any policy to the helper (inc/detail/unsigned_integer_basis.hpp:3035-3049); for `widen` the primary helper's error branch ends in `BOOST_SAFE_NUMBERS_UNREACHABLE` (:2280-2283, :2406-2409). `shl<overflow_policy::widen>(u8{1}, u8{1})` compiles and returns `u8{2}` (observed).
Suggested lane: L09
How to test: call `shl<widen>` and `shr<widen>` with overflowing operands at `-O0` and `-O2` and under UBSan; check `noexcept` (see Q-14).
After answers (Q-14): the lead stands and is now in contract. `shr<widen>` must be a compile error. `shl<widen>` is meant to be supported, so reaching the unreachable marker is undefined behavior in supported code, and the doc sentence is wrong for `shl` (C.POLICY.WIDEN.2).

## D-15: noexcept utilities terminate when an inner checked operation fails
Docs: "Computes the absolute difference between two integers without risk of underflow." (doc/integer_utilities.adoc:266); `div_ceil` and `next_multiple_of` are shown `noexcept` (:301, :331).
Code: `abs_diff`, `div_ceil` and `next_multiple_of` are `noexcept` and use the throwing operators (inc/integer_utilities.hpp:167-201); observed: `abs_diff(i8{127}, i8{-128})`, `div_ceil(u32{10}, u32{0})` and `next_multiple_of(u8{255}, u8{2})` call `std::terminate`.
Suggested lane: L09
How to test: frontier inputs for each function on signed, unsigned, policy and bounded types; observe exception, value or termination (see Q-11).
After answers (Q-11): the lead stands and is now in contract. Termination is a finding (S2) and the `noexcept` is to be removed (C.UTIL.ABSDIFF.1, C.UTIL.DIVCEIL.1).

## D-16: div_ceil and next_multiple_of do not compile for signed types
Docs: "Works with all safe integer types" with the constraint `integral_library_type` (doc/integer_utilities.adoc:300, :308).
Code: the signed branch evaluates `(r ^ b)` on safe signed values (inc/integer_utilities.hpp:189), and bitwise operators on signed types are a `static_assert`; `div_ceil(i32{7}, i32{2})` is rejected (observed).
Suggested lane: L09
How to test: instantiate both functions for `i8` to `i128` and `bounded_int`.
After answers (Q-11): the lead stands and is now in contract. The signed forms must compile (C.UTIL.DIVCEIL.1).

## D-17: ipow is documented noexcept and documented as throwing
Docs: "constexpr auto ipow(const T a, const T b) noexcept -> T;" (doc/integer_utilities.adoc:220) against "by default, throwing `std::overflow_error`" (:231).
Code: not `noexcept` (inc/integer_utilities.hpp:161); `ipow(u8{2}, u8{8})` throws `std::overflow_error` (observed).
Suggested lane: L09
How to test: `static_assert(!noexcept(ipow(...)))`; doc-only unless the signature changes.

## D-18: the true-zero test is a comparison with zero on GCC and Clang
Docs: "The zero test here is a true-zero test rather than a comparison against `0.0`" (doc/verification.adoc:111); the model header says the C++ "handles DAZ by bit inspection" (test/theorems/floats.why:46-48).
Code: `is_true_zero` inspects bits only on Intel compilers and otherwise returns `val == T{}` (inc/detail/float_basis.hpp:472-481).
Suggested lane: L07 (and L12)
How to test: set DAZ through MXCSR or FPCR, divide a finite value and zero by a subnormal, and compare the category with C.FLOAT.ZERO.1 (see Q-03).
After answers (Q-03): the DAZ true-zero claim is in contract, so the lead stands (C.FLOAT.ZERO.1, C.FLOAT.ENV.1).

## D-19: float checks disappear under finite-math optimization without any diagnostic
Docs: "an operand that is a quiet or signaling NaN causes the operation to throw `std::domain_error`" (doc/floats.adoc:191); no page mentions fast-math.
Code: classification relies on `val != val` and range compares with no `__FAST_MATH__` or `__FINITE_MATH_ONLY__` guard (inc/detail/float_basis.hpp:399-416); observed with GCC 16 `-O2 -ffinite-math-only`: `max + max` returns `inf`, no throw, `overflowing_add` flag false.
Suggested lane: L07
How to test: build the float probes with `-ffast-math` and `-ffinite-math-only` on GCC and Clang at `-O0` and `-O2` (see Q-02).
After answers (Q-02): out of contract. No finding about values or missed errors may rely on such a build (C.FLOAT.FASTMATH.1). What remains is the silence of the docs, a `doc` item.

## D-20: cmath value functions are not usable in constant expressions on Clang
Docs: "The value functions and the classification and comparison predicates are `constexpr`." (doc/cmath.adoc:73).
Code: the wrappers call `std::fn` directly (inc/cmath.hpp:35-52); `constexpr auto r = sqrt(f64{4.0});` compiles with GCC 16 and is rejected by Clang 21 (observed).
Suggested lane: L04
How to test: constant-evaluate each wrapper on both compilers; compare constant-evaluated and runtime bits where both exist (see Q-13).
After answers (Q-13): not an API finding. `constexpr` is promised only where the standard function is usable in constant expressions, so cmath.adoc:73 is at most a `doc` item. A different error outcome between constant evaluation and runtime stays a finding (C.CMATH.CONSTEXPR.1, C.CMATH.VALUE.2).

## D-21: cmath wrappers accept saturating and handler float types and always throw
Docs: "they accept `f32` and `f64` only" (doc/cmath.adoc:22); `sat_f64` is "raw IEEE 754 arithmetic with no checks at all" (doc/policies.adoc:22).
Code: the constraint is `non_bounded_float_library_type` and the result check takes only the underlying type (inc/cmath.hpp:35-52; inc/detail/float_basis.hpp:652-676); `sqrt(sat_f64{-1.0})` throws `std::domain_error` (observed).
Suggested lane: L07
How to test: call each wrapper with `sat_f32`, `sat_f64` and a recording handler type (see Q-20).
After answers (Q-20): the observed behavior is the contract (C.CMATH.TYPES.2). What remains is the doc gap.

## D-22: lround family returns an unspecified value for finite input out of range
Docs: "These return a safe integer type whose width matches the corresponding standard return type." (doc/cmath.adoc:314).
Code: `i64{static_cast<std::int64_t>(std::lround(v))}` after a non-finite check only (inc/cmath.hpp:251-259); `lround(f64{1e30}) == i64{INT64_MAX}` with no error on arm64 (observed); `long` is 32 bits on some supported targets.
Suggested lane: L07
How to test: inputs just inside and outside `LONG_MAX`, `LLONG_MAX` on LP64 and `-m32`; compare with the exact rounded value (see Q-12).
After answers (Q-12): the lead stands and is now in contract. A silent wrong value is S1 (C.CMATH.INT.2).

## D-23: gcd and lcm inherit undefined results from the standard functions
Docs: "Computes the greatest common divisor of two integers" (doc/numeric.adoc:23); `lcm` "Computes the least common multiple" (:50); both `noexcept`, no stated precondition.
Code: direct calls to `std::gcd` and `std::lcm` (inc/numeric.hpp:24-60); observed: `gcd(i8{-128}, i8{0}) == i8{-128}`, `lcm(u32{65536}, u32{65537}) == u32{65536}`, `lcm(i8{64}, i8{3}) == i8{-64}`, none with an error.
Suggested lane: L09
How to test: `gcd` with `MIN`; `lcm` of operands whose result exceeds `MAX`, for signed and unsigned, under UBSan and against cpp_int (see Q-12).
After answers (Q-12): the lead stands and is now in contract. A silent wrong value or undefined behavior is S1 (C.NUM.GCD.1, C.NUM.LCM.1).

## D-24: bit_ceil and bit_floor on bounded_uint construct the result inside a noexcept function
Docs: "bounded bit_ceil(40) = 64" (doc/bit.adoc:214); the functions are `noexcept` (:40, :52).
Code: the result is wrapped with `UnsignedInt{...}` (inc/bit.hpp:56-106), which for `bounded_uint` runs the checked constructor inside a `noexcept` function; observed: `bit_ceil(bounded_uint<0U, 50U>{40})` and `bit_floor(bounded_uint<10U, 20U>{12})` call `std::terminate`.
Suggested lane: L06
How to test: `bit_ceil` with `Max` between two powers of two, `bit_floor` with `Min` above the result; observe exception, termination or an out-of-domain object (see Q-12).
After answers (Q-12): the lead stands and is now in contract. An out-of-domain result must be reported, not stored and not terminated (C.BIT.CEIL.1).

## D-25: disabled operations are visible to requires expressions and traits in two different ways
Docs: "Disallowed operations, such as mixed type addition, will also show up at compile time." (doc/design.adoc:112).
Code: mixed-width operators and unsigned unary minus deduce their return type, so probing them is a hard error; signed bitwise operators and the bool constructor declare their signature, so `requires` and `std::is_constructible` report them as valid (inc/detail/unsigned_integer_basis.hpp:65-70, :193-197, :895-1030; inc/detail/signed_integer_basis.hpp:112-146).
Suggested lane: L10
How to test: evaluate standard concepts (`std::totally_ordered_with`, `std::equality_comparable_with`, `std::constructible_from`, `std::invocable<std::plus<>, ...>`) on rejected pairs (see Q-09). The harness must use whole-TU compile checks (PLAN 2.6).
After answers (Q-09): not a finding (C.API.MECH.1).

## D-26: constant-evaluated diagnostics use other messages than the runtime exceptions
Docs: "the message is the same diagnostic string the throwing policy would have used" (doc/policies.adoc:169), and design.adoc:96-97 shows the constant-evaluation message with the type name.
Code: for example constant-evaluated unsigned division throws "Unsigned division by zero" (inc/detail/unsigned_integer_basis.hpp:1878) while the runtime message is "Unsigned u8 division by zero" (:305-327).
Suggested lane: L04
How to test: message-level only (S4): compare compiler notes with runtime `what()` per operation.

## D-27: docs show outdated runtime messages
Docs: "safe_numbers threw: Overflow detected in unsigned addition" (doc/comparisons.adoc:227); the outputs at :250 and :255 are outdated in the same way.
Code: "Overflow detected in u8 addition" (inc/detail/unsigned_integer_basis.hpp:229-252), "Overflow in u32 to u8 conversion" (:454-501), "bounded_uint value out of range" (inc/bounded_integers.hpp:150).
Suggested lane: L10
How to test: run `examples/safe_numerics_comparison.cpp` (needs Boost.SafeNumerics) and diff the output; doc-only.

## D-28: several pages list only unsigned types where the constraints admit signed types
Docs: "These operate on the non-bounded unsigned types (`u8`, `u16`, `u32`, `u64`, `u128`)." (doc/byte_conversions.adoc:14; doc/numeric.adoc:14).
Code: the constraint is `non_bounded_integral_library_type`, and signed tests exist (inc/byte_conversions.hpp; inc/numeric.hpp; test/test_signed_to_from_be.cpp, test_signed_gcd.cpp).
Suggested lane: L09
How to test: signed `byteswap`, `to_be_bytes`, `from_le_bytes`, `midpoint`, `gcd`, `lcm` at `MIN`, `-1` and `MAX`.

## D-29: bounded_float availability differs between the page and the configuration macro
Docs: "Known-good versions are *GCC 10+*, *Clang 16+*, and *MSVC 19.30+*." (doc/bounded_float.adoc:14).
Code: enabled for Clang 18 or later, GCC 11 or later, MSVC 19.43 or later, or when `__cpp_nontype_template_args >= 201911L` (inc/detail/config.hpp:64).
Suggested lane: L10
How to test: doc-only; check `BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT` on each available compiler.

## D-30: small doc inconsistencies with no behavioral content
Docs: "every value change goes through one of the five checked binary operators" (doc/floats.adoc:282); doc/comparisons.adoc:77 also describes the constructors and arithmetic as `consteval`.
Code: four operators, `+ - * /` (inc/detail/float_basis.hpp:122-144); the constructors and operators are `constexpr`, not `consteval`.
Suggested lane: L10
How to test: doc-only.

## D-31: the float proof file cites line numbers that no longer match the header
Docs: "checked_float_addition       lines 525-561" (test/theorems/floats.why:26).
Code: `checked_float_addition` is at inc/detail/float_basis.hpp:698-735, and `error_category` at :521-529.
Suggested lane: L12
How to test: realign each WhyML function with its current C++ counterpart before comparing branch order.

## D-32: std::format works only with narrow format strings
Docs: "The formatters delegate to the underlying type's formatter, so all standard format specifiers for that type are supported." (doc/format.adoc:14).
Code: `format(const T&, std::format_context&)` and a base of `std::formatter<underlying>` for `char` only (inc/format.hpp:21-31); `std::format(L"{}", u32{65})` is rejected (observed).
Suggested lane: L01
How to test: wide format strings and `std::format_to` with other output iterators; decide with Matt whether wide formatting is promised.

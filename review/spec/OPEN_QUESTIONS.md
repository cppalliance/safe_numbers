# Open questions for Matt

Answer inline on the `Answer:` line of each entry, then run `/sn-review answers`.
Hunting does not start until that has happened (PLAN 6.1).

Status after `/sn-review answers` (2026-12-11): all 20 questions are answered and folded into
`CONTRACT.md`. Each entry ends with `Folded into:` and the clause ids that carry `ANSWERED(Q-nn)`.
`Reading:` says how an answer that is not a bare option letter was read. `Residual:` lists points the
answer left open; the clauses mark them "Not settled" and none of them blocks the hunt.

Each question changes what counts as a bug. "Observed today" is what a probe under
`review/scratch/contract/` showed on this machine (GCC 16.2 and Apple Clang 21, arm64, `-std=c++20`),
or says that it is a code reading. Observations describe the code; they do not decide the contract.

The three that matter most for the hunt: Q-01, Q-07 (with its sibling Q-06), Q-02.

---

## Q-01: left shift error frontier
Clauses affected: C.UINT.SHL.1, C.UINT.SHL.2, C.SIMD.UNSIGNED.1, C.CA.DIAG.1
Question: Is a left shift an error by the documented formula `bit_width(lhs) + rhs >= digits`, or only when
bits are actually lost (the result is not representable)? The formula rejects `u8{1} << u8{7}` (128 fits)
and `u8{0x80} << u8{0}`.
Options: (a) the formula is the contract, as written in policies.adoc:397, unsigned_integers.adoc:458 and
simd.adoc:240; (b) representability is the contract (error exactly when `lhs * 2^rhs > MAX` or
`rhs >= digits`), and the formula is off by one.
Observed today: `u8{1} << u8{7}` throws `std::overflow_error`; `u8{0x80} << u8{0}` throws;
`saturating_shl(u8{1}, u8{7}) == 255`; `checked_shl(u8{1}, u8{7})` is empty; `u8{1} << u8{6} == 64`
(p01_shift.cpp). The test suite does not pin the frontier: the success loop for `lhs == 1` stops at
`rhs < digits - 1` and the failure tests use shifts that really lose bits
(test/test_unsigned_bitwise_ops.cpp:210, :236-243).
Proposed default: (a), because three pages and the code state the same formula. Under (b) every input
with `bit_width(lhs) + rhs == digits` is a finding and the exhaustive sweeps (PLAN 6.2 item 7) will file
them all, so please answer before the harness is built.
Answer:

a

Folded into: C.UINT.SHL.1, C.UINT.SHL.2, C.UINT.TABLE.1, C.SIMD.UNSIGNED.1, C.CA.DIAG.1

## Q-02: fast-math and finite-math-only builds
Clauses affected: C.FLOAT.FASTMATH.1, and through it every C.FLOAT.*, C.CMATH.*, C.SIMD.FLOAT.* clause
Question: What is the contract for a translation unit compiled with `-ffast-math`, `-ffinite-math-only`
or `/fp:fast`?
Options: (a) out of contract: no float finding may rely on such a build; (b) must be diagnosed (for
example a `#error` or a documented statement), so a silent build is a `diagnostics` or `doc` finding but
wrong values are not; (c) the checks must still work, so a missed infinity or NaN is an S1 finding.
Observed today: GCC 16 `-O2 -ffinite-math-only` (and `-ffast-math`): `f64{max} + f64{max}` returns `inf`
with no exception, `f64{1.0} / f64{0.0}` returns `inf`, `f64{NaN} + f64{1.0}` returns NaN, and
`overflowing_add(max, max).second == false`. At `-O0 -ffast-math` the first two still throw and
`NaN + 1` throws `std::overflow_error`. Clang 21 `-O2 -ffast-math`: the first two throw, `NaN + 1` returns
1 without throwing. No diagnostic in any case (p03_multi.cpp TEST 8). The headers contain no
`__FAST_MATH__` or `__FINITE_MATH_ONLY__` test.
Proposed default: (a) for values and classification, plus one `doc` finding that the docs and headers are
silent, because the contract is defined on IEEE 754 semantics that these modes waive.
Answer:

a

Folded into: C.FLOAT.FASTMATH.1
Reading: option (a). C.FLOAT.FASTMATH.1 is the hub clause; CONTRACT section 0 applies it to every
C.FLOAT.*, C.CMATH.* and C.SIMD.FLOAT.* clause. The silence of the docs stays as lead D-19.

## Q-03: floating-point environment and evaluation method
Clauses affected: C.FLOAT.ENV.1, C.FLOAT.VALUE.1, C.FLOAT.CLASSIFY.1, C.FLOAT.ZERO.1, C.SIMD.FLOAT.1
Question: Under which conditions does "bit-identical to the bare operation" and the classification
contract hold: non-default rounding modes (`fesetround`), FP contraction (`-ffp-contract=fast`, the GCC
default in `gnu++` modes), x87 excess precision for the scalar types, and FTZ or DAZ set by the user?
Options: (a) only the default environment is in contract (round to nearest, no excess precision, no
FTZ or DAZ, reference compiled with the same contraction setting as the library side); (b) as (a), and
additionally the DAZ true-zero claim of verification.adoc:111 is in contract and x87 behaves as
simd.adoc:340-342 describes; (c) every environment is in contract and the reference is always the
strict IEEE result.
Observed today: not probed (arm64 host, no x87). Code reading: `is_true_zero` compares with `== T{}` on
every compiler except the Intel ones (inc/detail/float_basis.hpp:472-481).
Proposed default: (b), because the docs name round to nearest as the operating mode but make the DAZ
claim and the x87 notes explicitly. Under (b) a value difference that the bare operation built with the
same flags also shows is not a finding, while a classification that disagrees with the delivered value is.
Answer:

b

Folded into: C.FLOAT.ENV.1, C.FLOAT.VALUE.1, C.FLOAT.CLASSIFY.1, C.FLOAT.ZERO.1, C.SIMD.FLOAT.1
Reading: option (b) with the rule of its proposed default: a value difference that the bare
operation built with the same flags shows as well is not a finding; a classification that
disagrees with the delivered value is. A changed rounding mode and FTZ are out of contract.

## Q-04: integer construction from a builtin that is not the basis type
Clauses affected: C.UINT.CTOR.2, C.BOUNDED.CTOR.1
Question: Must `u8(300)`, `u8(-1)`, `u32(3.9)`, `i8(-1000)` and `bounded_uint<0U, 100U>(300)` be rejected?
The integer constructors take the basis type by value, so any builtin that converts implicitly is
accepted with parentheses; only `bool` is blocked. The float types delete every non-basis constructor.
Options: (a) allowed: the docs promise only that construction is explicit, and the documented
`u8{255}` and `bounded_uint<0u, 100u> x {100}` need the conversion from `int`; the silent truncation
with parentheses is the caller's builtin conversion; (b) a finding: a constructor argument of another
type must be rejected or range checked, as design.adoc:36-39 and floats.adoc:120-121 suggest.
Observed today: `u8(300) == 44`, `u32(3.9) == 3`, `i8(-1000) == 24`, `u8(-1) == 255`,
`bounded_uint<0U, 100U>(300) == 44`, all without error; the brace forms with out-of-range constants are
rejected by the language (p03_multi.cpp TEST 9; p02_conv.cpp).
Proposed default: (a), because rejecting non-basis arguments would also reject the documented `u8{255}`.
Hunters then record the truncation once as a design note, not as findings.
Answer:

a

Folded into: C.UINT.CTOR.2, C.BOUNDED.CTOR.1

## Q-05: conversion targets other than same-signedness integers
Clauses affected: C.CONV.TARGETS.1, C.CONV.SIGN.1, C.API.IMPLICIT.1
Question: Are the explicit conversions to `bool`, to character types and (for signed types) to `float`,
`double`, `long double` part of the API? If they are, what must an inexact integer to floating
conversion do, and must `static_cast<bool>(u32{2})` throw?
Options: (a) not part of the API: they exist only because the constraints use `std::is_unsigned_v` and
`std::is_signed_v`; accepting them is an API hole (S3) and any undefined behavior inside them is S1;
(b) part of the API with these rules: to `bool` behaves as narrowing to a one-bit range, to floating
point must be exact or throw `std::domain_error`; (c) part of the API with builtin semantics (rounding
allowed).
Observed today: `static_cast<bool>(u32{2})` throws `std::domain_error`
("Overflow in unsigned integer conversion"); `if (u8{2})` compiles and takes the true branch;
`static_cast<double>(i64{INT64_MAX})` and `static_cast<float>(i64{INT64_MAX})` return 9.22337e+18
without error; unsigned types do not convert to floating point; `i32` does not convert to `bool`
(p02_conv.cpp; p03_multi.cpp TEST 9). Code reading: the narrowing test for `i64` to `float` evaluates
`static_cast<std::int64_t>(std::numeric_limits<float>::max())` (inc/detail/signed_integer_basis.hpp:423).
Proposed default: (a), because simd.adoc:203 says the scalar types never convert between integers and
floating point and no page documents a `bool` conversion.
Answer:

a, we don't want to have implicit truthy values

Folded into: C.CONV.TARGETS.1, C.CONV.SIGN.1, C.API.IMPLICIT.1
Reading: option (a). The added sentence is read as: no contextual conversion to `bool` either, so
`if (x)`, `while (x)`, `!x`, `x && y`, `x || y` and `x ? a : b` must not compile.

## Q-06: from_chars: the output argument on failure, and bounded targets
Clauses affected: C.CHARCONV.FROM.3, C.CHARCONV.FROM.4, C.BOUNDED.INVARIANT.1
Question: When `from_chars` fails (`invalid_argument` or `result_out_of_range`), must `value` be left
unmodified as `std::from_chars` guarantees? For a bounded target, what must happen when the text is
invalid or parses to a number outside `[Min, Max]`: an error code or an exception?
Options: (a) standard semantics: `value` is unmodified on any failure; for bounded targets an
out-of-domain number returns `std::errc::result_out_of_range` and the function never throws;
(b) current behavior is the contract: `value` becomes zero on failure, and bounded targets throw
`std::domain_error`; (c) unspecified: only C.BOUNDED.INVARIANT.1 can be violated.
Observed today: `u32 v{77}`; `from_chars("xyz", v)` returns `invalid_argument` and `v == 0`;
`from_chars("256")` into `u8{77}` returns `result_out_of_range` and leaves 0; the same for `f64`
("xyz" and "1e400"). For `bounded_uint<10U, 20U>`: "xyz" throws `std::domain_error`
("bounded_uint value out of range") and so does "25" (p03_multi.cpp TEST 6). The charconv tests assert
successful round trips only, so no test pins either option (test/test_unsigned_charconv.cpp:87-91).
Proposed default: (a), because the function mirrors `std::from_chars`, reports errors through `ec`, and
today a parse failure throws or not depending on whether 0 lies inside the bounds.
Answer:

This should match the behavior of `std::from_chars`

Folded into: C.CHARCONV.FROM.3, C.CHARCONV.FROM.4, C.CHARCONV.FLOAT.1, C.BOUNDED.INVARIANT.1
Reading: option (a). `value` is unmodified on any failure, `ptr` is as in `std::from_chars`, and the
function never throws. For a bounded target `[Min, Max]` is the representable range, so a number
outside it gives `std::errc::result_out_of_range`.
Residual (does not block the hunt): the rule is applied to float `result_out_of_range` too, where
Boost.Charconv documents a deliberate difference from the standard (it stores +/-0 or +/-HUGE_VAL).
Say so if the Boost.Charconv behavior is wanted there.

## Q-07: stream extraction: out-of-range input and the value after failure
Clauses affected: C.IO.IN.4, C.IO.IN.2, C.POLICY.CONV.1, C.BOUNDED.INVARIANT.1
Question: What must `operator>>` do for (1) a number that does not fit an 8-bit type ("300" into `u8`),
(2) a `-` that follows leading whitespace into an unsigned type, (3) the target value after a failed
extraction, (4) invalid or out-of-domain text into a bounded type?
Options: (a) checked: (1) must fail (fail bit or `std::domain_error`), never truncate; (2) must throw
`std::domain_error` like a leading `-`; (3) standard behavior (0, or max or min on range error) is fine;
(4) out-of-domain numbers throw `std::domain_error`, invalid text sets the fail bit and never throws;
(b) current behavior is the contract.
Observed today: `u8 >> "300"` stores 44 with no fail bit; `i8 >> "200"` stores -56 with no fail bit;
`u32 >> " -5"` stores 4294967291 with no fail bit and no exception while `u32 >> "-5"` throws;
`u32 >> "abc"` stores 0 and sets the fail bit; `u32 >> "99999999999"` stores 4294967295 and sets the fail
bit; `bounded_uint<10U, 20U> >> "abc"` and `>> "25"` both throw `std::domain_error`
(p03_multi.cpp TEST 7). Tests: out-of-range text into `bounded_float` is expected to throw
`std::domain_error` (test/test_bounded_float_streaming.cpp:51-57) and "-42" into an unsigned type is
expected to throw (test/test_unsigned_streaming.cpp:250-251); items (1), (2) and (3) are untested.
Proposed default: (a), because iostream.adoc:17 says reading a negative value throws, policies.adoc:106
says extraction always throws on error, and design.adoc:66 says a safe value is always exactly its
numeric value. Under (a) items (1) and (2) are S1 candidates.
Answer:

a

Folded into: C.IO.IN.4, C.IO.IN.2, C.POLICY.CONV.1, C.BOUNDED.INVARIANT.1
Reading: option (a). Item (1) accepts either the fail bit or `std::domain_error`. Item (3) is read as
permitted, not required. A bounded target stays inside its domain after any failure.

## Q-08: exception guarantee of compound assignment, increment and decrement
Clauses affected: C.UINT.COMPOUND.2, C.SINT.COMPOUND.1, C.BOUNDED.COMPOUND.1
Question: When `x op= y`, `++x` or `--x` throws (throwing policy or throwing handler), must `x` keep its
prior value for the scalar and bounded types, as simd.adoc:42 promises for vectors?
Options: (a) strong guarantee: `x` is unchanged; (b) basic guarantee: `x` holds a valid value (inside the
domain for bounded types) but not necessarily the old one.
Observed today: code reading only: scalar and bounded compound assignment is `*this = *this op rhs`, and
`++` and `--` check before writing (inc/detail/unsigned_integer_basis.hpp:1045, :2102-2124;
inc/bounded_integers.hpp:501, :539-576).
Proposed default: (a), because the vector page states it and the semantic rule ties lanes to scalars.
Answer:

a

Folded into: C.UINT.COMPOUND.2, C.SINT.COMPOUND.1, C.BOUNDED.COMPOUND.1

## Q-09: must disabled operations be visible to concepts and type traits
Clauses affected: C.API.MECH.1 and every clause with oracle "TU fails to compile"
Question: Is it a finding when a `requires` expression or a trait reports a disabled operation as valid
(`std::is_constructible_v<u8, bool>`, `requires { i32{} & i32{}; }`), or when probing a disabled
operation in a `requires` expression is a hard error instead of `false` (mixed widths, `-u32{}`)?
Options: (a) no: a hard error with a `static_assert` message at the point of use is the documented design;
(b) yes: disabled operations must be SFINAE-friendly, so each such case is an API finding (S3).
Observed today: `std::is_constructible_v<u8, bool>` is true; `requires { a & a; }` is satisfied for `i32`;
`requires { -a; }` with `u32` and `requires { a + b; }` with `u8` and `u16` are hard errors (the library
`static_assert` fires while the expression is checked); `std::equality_comparable_with<u8, u16>` is false
(review/scratch/contract/cc/).
Proposed default: (a), because design.adoc:244 and :252 promise a `static_assert` message, which needs the
function to exist. Under (a) the harness must use whole-TU compile checks, not `requires` (PLAN 2.6).
Answer:

a

Folded into: C.API.MECH.1
Reading: option (a). C.API.MECH.1 is the hub clause; CONTRACT section 0 applies it to every clause
whose oracle is "TU fails to compile".

## Q-10: exception type for a bounded result that fits the basis type but leaves [Min, Max]
Clauses affected: C.BOUNDED.ARITH.2, C.BOUNDED.COMPOUND.1
Question: For `bounded_uint<0, 100>`: `60 + 50`, and `++` at `Max` when `Max` is below the basis maximum:
`std::domain_error` or `std::overflow_error` (and `std::underflow_error` below `Min`)?
Options: (a) `std::domain_error`, as bounded_int.adoc:93, :106-107, comparisons.adoc:259 and probe P10 say;
`std::overflow_error` and `std::underflow_error` only when the basis type itself overflows;
(b) `std::overflow_error` above `Max` and `std::underflow_error` below `Min`, as bounded_uint.adoc:178-180
and :206-207 say.
Observed today: code reading: `std::domain_error` ("bounded_uint addition result out of range") for the
in-basis case, `std::overflow_error` only on basis overflow (inc/bounded_integers.hpp:266-292, :546-572).
The tests assert exactly that split (test/test_unsigned_bounded_addition.cpp:68-85;
test/test_unsigned_bounded_subtraction.cpp:73-84).
Proposed default: (a), because three doc sources and the tests agree and the bounded_uint page
contradicts itself at :206.
Answer:

a, because it's exceeding the domain of the narrowed type

Folded into: C.BOUNDED.ARITH.2, C.BOUNDED.COMPOUND.1

## Q-11: noexcept utilities that hit an error
Clauses affected: C.UTIL.ABSDIFF.1, C.UTIL.DIVCEIL.1
Question: `abs_diff`, `div_ceil` and `next_multiple_of` are `noexcept` but run checked operations inside.
What must happen for `abs_diff(i8{127}, i8{-128})`, `div_ceil(x, 0)`, `next_multiple_of(u8{255}, u8{2})`,
and must `div_ceil` and `next_multiple_of` compile for signed types?
Options: (a) the error must reach the caller through the type's policy (an exception by default), so
`std::terminate` is a finding (S2) and the signed forms must compile; (b) `b == 0` is a precondition and
termination there is acceptable, but the overflow cases are findings; (c) termination is the intended
behavior of these `noexcept` functions and none is a finding.
Observed today: all three calls end in `std::terminate` with the scalar exception in flight;
`div_ceil(i32{7}, i32{2})` fails to compile ("Bitwise XOR is deliberately disabled for signed safe
integers"), although the constraint admits signed types (p03_multi.cpp TEST 2 to 5). The tests for the
three functions contain no error case, and those for `div_ceil` and `next_multiple_of` no signed case
(test/test_signed_abs_diff.cpp, test_div_ceil.cpp, test_next_multiple_of.cpp).
Proposed default: (a), because PLAN 1 lists termination where none is due as a finding class and no page
mentions `std::terminate`.
Answer:

a, the noexcept should be removed 

Folded into: C.UTIL.ABSDIFF.1, C.UTIL.DIVCEIL.1
Reading: option (a). In addition the `noexcept` of `abs_diff`, `div_ceil` and `next_multiple_of` is
treated as a defect to be removed, not as a promise.
Residual (does not block the hunt): the answer does not fix the exception type; the clauses derive
it from the failing inner operation and mark it DERIVED. `next_multiple_of` with a negative `b` is
left unsettled because the page's two definitions disagree there.

## Q-12: functions that delegate to a standard function with undefined or unspecified results
Clauses affected: C.BIT.CEIL.1, C.NUM.GCD.1, C.NUM.LCM.1, C.CMATH.INT.2
Question: Is it a finding when a safe function inherits undefined or unspecified behavior from the
standard function it wraps: `lcm` whose result is not representable, `gcd(MIN, 0)`, `lround` of a finite
value beyond the integer range, `bit_ceil` above the largest power of two (documented as undefined),
and `bit_ceil` or `bit_floor` of a `bounded_uint` whose result leaves `[Min, Max]`?
Options: (a) yes for all except the documented `bit_ceil` case on non-bounded types: a silent wrong value
or undefined behavior from valid arguments is S1, and a bounded result outside the domain must be
reported, not stored and not terminated; (b) no: these are preconditions inherited from the standard
functions, to be documented; (c) yes for all, including documented `bit_ceil`.
Observed today: `gcd(i8{-128}, i8{0}) == i8{-128}`; `lround(f64{1e30}) == i64{INT64_MAX}` with no error on
arm64 (p03_multi.cpp TEST 10); `lcm(u32{65536}, u32{65537}) == u32{65536}` and
`lcm(i8{64}, i8{3}) == i8{-64}` with no error; `bit_ceil(bounded_uint<0U, 50U>{40})` and
`bit_floor(bounded_uint<10U, 20U>{12})` call `std::terminate` with `std::domain_error` in flight
(ex/extra.cpp TEST 1 to 3).
Proposed default: (a), because bit.adoc:44 documents only the `bit_ceil` case and PLAN 3 rates undefined
behavior reachable from valid user code as S1.
Answer:

a

Folded into: C.BIT.CEIL.1, C.BIT.STD.1, C.NUM.GCD.1, C.NUM.LCM.1, C.CMATH.INT.2
Residual (does not block the hunt): the answer fixes "no silent wrong value, no undefined behavior,
no termination". It does not say how `gcd`, `lcm` and the `lround` family report the error
(exception type, policy forms, the documented `noexcept`), nor the exception type for a bounded
`bit_ceil` or `bit_floor` result outside the domain.

## Q-13: cmath value fidelity and constant evaluation
Clauses affected: C.CMATH.VALUE.2, C.CMATH.CONSTEXPR.1
Question: Must a `<cmath>` wrapper be usable in constant expressions on every supported compiler, and
must a constant-evaluated call return the same bits as the runtime call?
Options: (a) `constexpr` is promised only where the standard library function is usable in constant
expressions; a last-bit difference between compile time and runtime is not a finding, but a different
error outcome is; (b) both are promised everywhere: a compiler that rejects `constexpr auto r =
sqrt(f64{4.0})` and any bit difference are findings.
Observed today: `constexpr auto r = sqrt(f64{4.0});` and `floor` compile with GCC 16 and fail with
Clang 21 (review/scratch/contract/cc/constexpr_sqrt.cpp, constexpr_floor.cpp).
Proposed default: (a), with the Clang rejection recorded as a `doc` finding against cmath.adoc:73.
Answer:

a

Folded into: C.CMATH.VALUE.2, C.CMATH.CONSTEXPR.1

## Q-14: shl and shr with overflow_policy::widen
Clauses affected: C.POLICY.WIDEN.2
Question: The docs say `widen` "is not supported" for `shl` and `shr`. Must `shl<overflow_policy::widen>`
and `shr<overflow_policy::widen>` be compile errors, as `sub<widen>`, `div<widen>` and `mod<widen>` are?
Options: (a) yes: compiling is an API finding, and reaching `BOOST_SAFE_NUMBERS_UNREACHABLE` on overflow
is undefined behavior from accepted code (S1); (b) no: calling them is outside the contract.
Observed today: `shl<overflow_policy::widen>(u8{1}, u8{1})` compiles and returns `u8{2}`;
`shr<overflow_policy::widen>` compiles; `sub<overflow_policy::widen>` is rejected (p03_multi.cpp TEST 1;
review/scratch/contract/cc/). Code reading: on overflow the primary helper falls through to
`BOOST_SAFE_NUMBERS_UNREACHABLE` (inc/detail/unsigned_integer_basis.hpp:2280-2283).
Proposed default: (a), because every other unsupported policy and operation pair is a `static_assert`.
Answer:

I think that widen should be supported for shl, but makes no sense for shr

Folded into: C.POLICY.WIDEN.2, C.POLICY.WIDEN.1, C.POLICY.EQUIV.2, C.UINT.TABLE.1
Reading: neither option as written. `shr<overflow_policy::widen>` must be a compile error.
`shl<overflow_policy::widen>` must compile, must not have undefined behavior and must not return a
wrong value silently.
Residual (does not block the hunt): the result type of `shl<widen>`, its error condition and its
response when `lhs * 2^rhs` does not fit the wider type, whether the Q-01 formula applies to it, its
`noexcept`, the 128-bit types, and whether a named `widening_shl` is wanted.

## Q-15: which types may be used as bounds
Clauses affected: C.BOUNDED.BOUNDTYPES.1, C.BOUNDED.TYPE.1
Question: The docs say bounds may be the library's safe types (`bounded_uint<u8{0}, u8{100}>` in
random.adoc:113). That does not compile. Separately, `bounded_int<-1.0, 1.0>` compiles. What is the
contract for bound types?
Options: (a) builtin integer bounds only (and `float` or `double` for `bounded_float`): the safe-type
sentences are doc bugs, and accepting floating bounds for `bounded_int` is an API finding;
(b) safe types must work as bounds: their rejection is an API finding ("rejects valid code").
Observed today: `bounded_uint<u8{0}, u8{100}>` is rejected by GCC 16 and Clang 21 ("not a structural
type"); `bounded_int<-1.0, 1.0> x {std::int8_t{0}};` compiles on both, as do
`detail::signed_integer_basis<double>` and `detail::unsigned_integer_basis<bool>`
(review/scratch/contract/cc/).
Proposed default: (a) for the hunt, with the safe-type claim filed once as a `doc` finding.
Answer:

Both a and b should work

Folded into: C.BOUNDED.BOUNDTYPES.1, C.BOUNDED.TYPE.1
Reading: both kinds of bounds are valid: builtin integers (they work today) and the library's safe
types (rejected today, so an API finding). Floating bounds for `bounded_int` are not addressed by the
answer; bounded_int.adoc:14 ("any signed integer type") stands, so accepting them stays a lead.
Residual (does not block the hunt): policy forms as bounds, a safe bound mixed with a builtin
bound, character types as bounds.

## Q-16: numeric_limits values for the unsigned types
Clauses affected: C.LIMITS.INT.2, C.LIMITS.INT.1
Question: The page says every member delegates to the basis type, and its tables say `is_modulo` is
`false`, `max_digits10` is 3, 5, 10, 20, 39 and `digits10` of `u64` is 18. Delegation gives `true`, 0
and 19. Which is the contract?
Options: (a) delegation: the tables are doc bugs (S4); (b) the tables: `is_modulo == false` (the types do
not wrap) and the listed digits are required, so the code is wrong.
Observed today: `numeric_limits<u8>::is_modulo == true` (also for `sat_u8`), `max_digits10 == 0` for every
unsigned type, `numeric_limits<u64>::digits10 == 19` (p02_conv.cpp).
Proposed default: (a) for `digits10` and `max_digits10`, which are the standard values. For `is_modulo`
the table gives a reason ("throws instead"), so please confirm.
Answer:

a

Folded into: C.LIMITS.INT.2, C.LIMITS.INT.1

## Q-17: direct conversion between different safe types
Clauses affected: C.CONV.SAFE2SAFE.1, C.CONV.SIGN.1, C.API.VALID.1
Question: Is `static_cast<i32>(i16_value)` or `static_cast<u32>(i32_value)` part of the API? Two examples
in signed_integers.adoc use it (:163-165, :179); policies.adoc:233 and floats.adoc:302 go through the
builtin type instead; simd.adoc:203 says the scalar types never convert between signed and unsigned.
Options: (a) not part of the API: conversion between safe types always goes through the builtin type,
and the two examples are doc bugs; (b) part of the API: same-signedness widening and checked narrowing
between safe types must compile (their absence is an API finding), and signed to unsigned needs a
stated rule.
Observed today: no conversion between two different safe scalar types compiles: `u8` to `u16`, `u16` to
`u8`, `i16` to `i32`, `i32` to `u32`, `u32` to `i32`, `u8` to `sat_u8`, `f32` to `f64` (p02_conv.cpp).
Proposed default: (a), because three pages show the two-step form. Under (a) lane L03 tests safe to
builtin conversions only.
Answer:

b. signed to unsigned and vice versa should work with `static_cast` but check that the conversion is valid and throw (or follow the policy) if it is not

Folded into: C.CONV.SAFE2SAFE.1, C.CONV.SIGN.1, C.API.VALID.1, C.POLICY.CONV.1
Reading: option (b): widening and checked narrowing between safe integer types of one signedness
must compile. Added rule: `static_cast` from signed to unsigned and from unsigned to signed between
safe integer types must compile and check that the value is representable.
Residual (does not block the hunt): "throw (or follow the policy)" admits two responses for
`sat_*`, `strict_*` and handler types, so the clause requires a throw only for the default types and
names no exception type. The answer is not extended to `f32` with `f64`, to conversions between
policy forms, or to a safe type converting to a builtin type of the other signedness.

## Q-18: default construction of bounded types
Clauses affected: C.BOUNDED.CTOR.2
Question: bounded_uint.adoc:108 says the value "is default-initialized to `Min`". Must `bounded_uint`
(and the other bounded types) be default constructible?
Options: (a) no: there is deliberately no default constructor and the sentence is a doc bug;
(b) yes: a default constructor yielding `Min` must exist.
Observed today: `bounded_uint<1U, 10U> x;` and `x {};` are rejected by GCC 16 and Clang 21
(review/scratch/contract/cc/bounded_default.cpp).
Proposed default: (a).
Answer:

a

Folded into: C.BOUNDED.CTOR.2

## Q-19: bounded types under policies and handlers
Clauses affected: C.BOUNDED.POLICY.1
Question: The bounded templates have no policy parameter and always throw. Is that the contract, and are
the named free functions (`saturating_add`, `checked_add`, `add<Policy>`) meant to reject bounded
operands?
Options: (a) yes: bounded types are throwing only, and policy free functions on bounded operands are
not part of the API; (b) bounded types should be usable with saturating or handler semantics, so the
current behavior is incomplete (out of scope for bug hunting either way).
Observed today: code reading: `basis_type` is always the `throw_exception` alias
(inc/bounded_integers.hpp:77-80, :659-670) and each bounded operator throws directly.
Proposed default: (a). Hunters then test only the throwing behavior of bounded types.
Answer:

b, the bounded templates should have the same policy options as the regular types

Folded into: C.BOUNDED.POLICY.1
Reading: option (b), including its "out of scope for bug hunting either way". The missing policy
options are recorded once as a feature gap, and the other C.BOUNDED.* clauses keep describing the
throwing behavior that exists.
Residual (does not block the hunt): what each policy means for a bounded type.

## Q-20: cmath wrappers on saturating and handler float types
Clauses affected: C.CMATH.TYPES.2
Question: What must `sqrt(sat_f64{-1.0})` or `exp(basic_f64<H>{1000.0})` do? The page names `f32` and `f64`
only, and `sat_f64` is documented as "no checks at all".
Options: (a) the wrappers are for `f32` and `f64` only and the other forms must be rejected (accepting
them is an API finding); (b) they must follow the type's policy: raw result for `sat_*`, `on_error` for
handlers; (c) they always throw on a non-finite result, as observed.
Observed today: `sqrt(sat_f64{-1.0})` throws `std::domain_error` ("Domain error detected in f64 sqrt")
(p03_multi.cpp TEST 10).
Proposed default: (c) for the hunt, because cmath.adoc:28 states the throw without a policy exception;
record the gap as a `doc` item.
Answer:

c

Folded into: C.CMATH.TYPES.2

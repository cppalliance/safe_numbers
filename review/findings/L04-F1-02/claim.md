---
id: L04-F1-02
lane: L04
framing: F2
title: Float operations whose policy promises a value (value-returning handler, overflowing_*, sat_f32/sat_f64) are not constant expressions when the IEEE result is not finite
contract: C.POLICY.CONSTEXPR.1
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.POLICY.CONSTEXPR.1 (DOC, doc/modules/ROOT/pages/policies.adoc:194): "A handler that returns a value
works in constant expressions". The same clause: `overflowing_*` evaluate to their defined value in
constant evaluation (that sentence is marked DERIVED), and saturating overflow "is a defined value,
so it works in constant expressions" (policies.adoc:242, shown for `sat_u8`).

C.FLOAT.CONSTEXPR.1 (DOC, floats.adoc:328-331): "All operations are `constexpr`-compatible"; an
exceptional result is a compile error for `f32` and `f64` "since the throwing branch is reached";
the classification and the value are the same as at runtime.

C.FLOAT.OVF.1: `overflowing_add sub mul div` return the raw IEEE result and a flag and "do not throw
for any input, including a zero divisor". C.FLOAT.SAT.1: `sat_f32`/`sat_f64` are raw IEEE: "overflow
yields an infinity, NaN propagates, division by zero yields an infinity or NaN". C.FLOAT.HANDLER.1:
the handler's return value is the result.

None of these forms has a throwing branch, so each of the calls below must be a constant expression
with the value it has at runtime (PLAN 2.4, constant evaluation vs runtime).

## Observed

The calls are rejected in constant evaluation; at runtime each returns the IEEE value (and flag)
without error. Which calls are rejected depends on the compiler:

| Call | GCC 16.2 | Apple Clang 21, Clang 23 | Runtime (all configs) |
|---|---|---|---|
| `basic_f64<wrapping_handler>{max} + {max}` | not constant | constant, `+inf` | `+inf` |
| `overflowing_add(f64{max}, f64{max})` | not constant | constant, `(+inf, true)` | `(+inf, true)` |
| `sat_f64{max} + sat_f64{max}` | not constant | constant, `+inf` | `+inf` |
| `sat_f32{max} * sat_f32{2}` | not constant | constant, `+inf` | `+inf` |
| `basic_f64<wrapping_handler>{1} / {0}` | not constant | not constant | `+inf` |
| `overflowing_div(f64{1}, f64{0})` | not constant | not constant | `(+inf, true)` |
| `sat_f64{1} / sat_f64{0}` | not constant | not constant | `+inf` |
| `basic_f64<wrapping_handler>{NaN} + {1}` | constant, NaN | not constant | NaN |
| `overflowing_add(f64{NaN}, f64{1})` | constant, `(NaN, true)` | not constant | `(NaN, true)` |
| `sat_f64{NaN} + sat_f64{1}` | constant, NaN | not constant | NaN |
| `overflowing_sub(f64{inf}, f64{inf})` | not constant | not constant | `(NaN, true)` |

The library evaluates `lhs op rhs` on the basis type before any classification
(include/boost/safe_numbers/detail/float_basis.hpp:701 `res = lhs + rhs;`, :850 for `saturate`, :2031 for `overflowing_add`), and
the compilers do not fold that expression: GCC refuses an operation on finite operands that
overflows, an indeterminate form and a division by zero; Clang refuses any operation that yields a
NaN and a division by zero.

Extent (sweep over every pair of 29 edge bit patterns, `+ - * /`, forms `sat_`, `overflowing_*`, two
value-returning handlers): 704 of 13,456 `f64` cases are not constant on GCC and 6,632 on Clang; in
every one of them runtime returns a value. Wherever both contexts produce a value, the value (NaN
payload aside), the flag and the handler's `error_kind` agree.

Controls in the reproducer (all hold in every config): the same forms with finite results are
constant expressions; `sat_u8{255} + sat_u8{1}`, `basic_u8<wrapping_handler>{255} + {1}` and
`overflowing_add(u8{255}, u8{1})` are constant expressions; comparing stored infinities and NaNs is a
constant expression.

## Reproduce
review/findings/L04-F1-02/run.sh

---
id: L03-F1-03
lane: L03
framing: F3
title: i64 converts to float, and the range test of that conversion is undefined behavior, so static_cast<float>(i64{5}) throws std::domain_error at clang -O2 and traps at clang -O1
contract: C.CONV.TARGETS.1
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L06-F3-02
---
## Expected (per contract)

C.CONV.TARGETS.1 (ANSWERED(Q-05)): "A safe integer type must not convert to `bool`, to a character
type or to a floating-point type." Item (b): "That one of these conversions compiles is an API hole
(class `api`, S3)." Item (c): "Undefined behavior inside one that compiles (for example in the
range test of a floating target) is S1."

C.CONV.SINT.1 (DOC, signed_integers.adoc:64-66): a narrowing conversion throws `std::domain_error`
only "when the value is above `B`'s maximum or below `B`'s minimum".

PLAN 2.5: constant evaluation rejects core-language undefined behavior.

## Observed

`signed_integer_basis<BasisType, ErrorPolicy>::operator OtherBasis()`
(`include/boost/safe_numbers/detail/signed_integer_basis.hpp:417-434`) is constrained with
`fundamental_signed_integral`, which is `std::is_signed_v` and therefore true for `float`, `double`
and `long double`. `static_cast<float>(x)` compiles for every signed safe type and policy form.

When `sizeof(OtherBasis) < sizeof(BasisType)` the operator runs the narrowing test of lines
421-428:

    if (basis_ > static_cast<BasisType>(std::numeric_limits<OtherBasis>::max()))
    ...
    else if (basis_ < static_cast<BasisType>(std::numeric_limits<OtherBasis>::min()))

For `OtherBasis = float` and `BasisType = std::int64_t` this evaluates
`static_cast<std::int64_t>(FLT_MAX)`. The value 3.4028235e38 is outside the range of
`std::int64_t`, so the conversion is undefined behavior ([conv.fpint]). It is executed for every
source value.

Source value: 5, which `float` represents exactly. Types: `i64` and `sat_i64` (same operator
template; the output is the same for both).

| config | `static_cast<float>(i64{5})` at runtime | same expression in constant evaluation |
|---|---|---|
| gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array | returns 5 | rejected: "`(long long int)3.40282347e+38f` is not a constant expression" at signed_integer_basis.hpp:423:22 |
| clang-O0 | returns 5 | rejected: "value 3.4028235E+38 is outside the range of representable values of type 'long long'" at signed_integer_basis.hpp:423:45 |
| clang-O2 (Apple clang 21) | throws `std::domain_error` "Overflow in signed integer conversion" for the value 5 | as clang-O0 |
| clang-asan (Apple clang 21, `-O1`) | the process dies with signal 5 (SIGTRAP), no output | as clang-O0 |
| clang-ubsan, clang-fuzz | UBSan abort: "signed_integer_basis.hpp:423:45: runtime error: 3.40282e+38 is outside the range of representable values of type 'long long'" | as clang-O0 |

The constant-evaluation column is decided in every config by the reproducer's probe; the quoted
diagnostic texts were captured in gcc-O2 and clang-O2.

The controls `static_cast<std::int32_t>(i64{5})` (narrowing, integer target) and
`static_cast<double>(i64{5})` (no narrowing) are constant expressions on both compilers.

Other source and target pairs, observed separately and not part of the reproducer: `static_cast<float>(i32{5})`, `static_cast<float>(i16{5})`,
`static_cast<double>(i64{5})` and `static_cast<long double>(i64{5})` take the non-narrowing branch
on this host and are constant expressions; `i128` to `float`, `double` and `long double` take the
narrowing branch through Boost.Int128 and are constant expressions (no undefined behavior
observed, clang-ubsan clean).

Relation to L06-F3-02: that finding reports the same pattern in the conversion operator of
`bounded_int` (`bounded_integers.hpp:749-780`) and names this scalar operator as separate code that
it does not cover. The symptom differs: at clang-O2 the `bounded_int` conversion returns 5, while
the scalar `i64` conversion throws.

Not claimed (C.CONV.TARGETS.1 (d)): the value or the exception of a floating conversion that has
no undefined behavior, for example `static_cast<double>(i128{-1})` throwing `std::domain_error`
because the lower limit is taken from `std::numeric_limits<double>::min()`.

## Reproduce

review/findings/L03-F1-03/run.sh

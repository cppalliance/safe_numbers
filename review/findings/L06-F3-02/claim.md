---
id: L06-F3-02
lane: L06
framing: F3
title: bounded_int converts to float, and the range test of that conversion is undefined behavior, so an in-range value traps or throws at clang -O1
contract: C.CONV.TARGETS.1
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: D-04
---
## Expected (per contract)

C.CONV.TARGETS.1 (ANSWERED(Q-05)): "A safe integer type must not convert to `bool`, to a character
type or to a floating-point type." Item (b): "That one of these conversions compiles is an API hole
(class `api`, S3)." Item (c): "Undefined behavior inside one that compiles (for example in the
range test of a floating target) is S1."

C.BOUNDED.CONV.1 (DOC, bounded_int.adoc:48-56): the conversion template of `bounded_int` targets
signed integer types (`template <SignedType T> explicit constexpr operator T() const`); a narrowing
conversion throws `std::domain_error` only "when the value does not fit the target".

PLAN 2.5: constant evaluation rejects core-language undefined behavior.

## Observed

`bounded_int<Min, Max>::operator OtherBasis()` (`include/boost/safe_numbers/bounded_integers.hpp:749-780`)
is constrained with `is_fundamental_signed_integral_v`, which is `std::is_signed_v` and therefore
true for `float`, `double` and `long double`. `static_cast<float>(x)` compiles for every
`bounded_int`.

When `sizeof(OtherBasis) < sizeof(basis_type)` the operator runs the narrowing test of lines
759-760:

    raw > static_cast<underlying>(std::numeric_limits<raw_other>::max()) ||
    raw < static_cast<underlying>(std::numeric_limits<raw_other>::min())

For `OtherBasis = float` and an `i64` basis this evaluates `static_cast<long long>(FLT_MAX)`. The
value 3.4028235e38 is outside the range of `long long`, so the conversion is undefined behavior
([conv.fpint]). It is executed for every source value.

Type under test: `bounded_int<-5000000000LL, 5000000000LL>` (basis `i64`). Source value: 5, which
`float` represents exactly.

| config | `static_cast<float>(b{5})` at runtime | same expression in constant evaluation |
|---|---|---|
| gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array | returns 5 | rejected: "`(underlying_type_t)3.40282347e+38f` is not a constant expression" at bounded_integers.hpp:759:23 |
| clang-O0, clang-O2 | returns 5 | rejected: "value 3.4028235E+38 is outside the range of representable values of type 'long long'" at bounded_integers.hpp:759:74 |
| clang-ubsan, clang-fuzz | UBSan abort: "bounded_integers.hpp:759:74: runtime error: 3.40282e+38 is outside the range of representable values of type 'long long'" | as clang-O2 |
| clang-asan (Apple clang 21, `-O1`) | throws `std::domain_error` "bounded_int value out of range" for the value 5 | as clang-O2 |

The constant-evaluation column is decided in every config by the reproducer's probe; the quoted
diagnostic texts were captured in gcc-O2 and clang-O2.

The controls `static_cast<std::int32_t>(b{5})` (narrowing, integer target) and
`static_cast<double>(b{5})` (no narrowing) are constant expressions on both compilers and return 5.

The clang-asan row does not come from the sanitizer. The optimizer treats the conversion as
unreachable at `-O1`. The same result appears without any sanitizer when `-O1` or `-Og` is
appended to the clang-O2 command line (Apple clang 21), and with Homebrew clang 23 at `-O1`:
`repro.cpp` reports the bogus `std::domain_error`, whose message belongs to the constructor, not
to the conversion. In a program that does nothing but construct the object and convert it, the
process dies with SIGTRAP (exit status 133, a `brk` instruction in place of the conversion).

Further observation on the same two lines, not filed separately (C.CONV.TARGETS.1 (d)): the lower
limit uses `std::numeric_limits<float>::min()`, the smallest positive normal value, which converts
to 0. In gcc-O0, gcc-O2, clang-O0 and clang-O2, `static_cast<float>(b{-1})` therefore throws
`std::domain_error` "bounded_int conversion overflow" although -1 fits. The same throw occurs for
`float` and `double` targets from an `i128` basis; no undefined behavior was observed there
(clang-ubsan is clean), because that cast goes through Boost.Int128.

`bounded_uint` has no floating target (`std::is_unsigned_v` is false for floating types).

D-04 names the same pattern in the scalar signed types
(`include/boost/safe_numbers/detail/signed_integer_basis.hpp:417-434`). The `bounded_int` operator
is separate code. The scalar conversion is not part of this finding; for triage: `static_cast<float>(i64{5})`
gives the same UBSan report at signed_integer_basis.hpp:423:45 and the same SIGTRAP at Apple clang `-O1`.

## Reproduce

review/findings/L06-F3-02/run.sh
